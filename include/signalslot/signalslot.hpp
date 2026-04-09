/**
 * @file signalslot.hpp
 * @brief C++17 Qt-like signal/slot mechanism
 *
 * Features:
 *   - Strong type matching (compile-time checked via std::is_invocable)
 *   - Async-safe dispatch via AsyncDispatcher
 *   - RAII ScopedConnection & Connection management
 *   - Header-only, no external dependencies
 */

#ifndef SIGNALSLOT_HPP
#define SIGNALSLOT_HPP

#include <atomic>
#include <cstddef>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace signalslot {

// ============================================================================
//  AsyncDispatcher — thread-safe task queue
// ============================================================================

class AsyncDispatcher {
public:
    using Task = std::function<void()>;

    AsyncDispatcher() : running_(false) {}
    ~AsyncDispatcher() { stop(); }

    AsyncDispatcher(const AsyncDispatcher&) = delete;
    AsyncDispatcher& operator=(const AsyncDispatcher&) = delete;

    void start() {
        std::lock_guard<std::mutex> lk(mutex_);
        if (running_) return;
        running_ = true;
        thread_ = std::thread([this] { loop(); });
    }

    void stop() {
        {
            std::lock_guard<std::mutex> lk(mutex_);
            if (!running_) return;
            running_ = false;
        }
        cv_.notify_all();
        if (thread_.joinable()) thread_.join();
    }

    [[nodiscard]] bool isRunning() const noexcept { return running_.load(); }

    template<typename F>
    void post(F&& f) {
        {
            std::lock_guard<std::mutex> lk(mutex_);
            queue_.push(std::forward<F>(f));
        }
        cv_.notify_one();
    }

    void flush() {
        Task task;
        for (;;) {
            {
                std::lock_guard<std::mutex> lk(mutex_);
                if (queue_.empty()) return;
                task = std::move(queue_.front());
                queue_.pop();
            }
            if (task) task();
        }
    }

private:
    void loop() {
        for (;;) {
            Task task;
            {
                std::unique_lock<std::mutex> lk(mutex_);
                cv_.wait(lk, [&] { return !running_ || !queue_.empty(); });
                if (!running_ && queue_.empty()) return;
                if (queue_.empty()) continue;
                task = std::move(queue_.front());
                queue_.pop();
            }
            if (task) task();
        }
    }

    std::atomic<bool> running_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::queue<Task> queue_;
    std::thread thread_;
};

// ============================================================================
//  detail — type-erased slot implementation
// ============================================================================

namespace detail {

template<typename... Args>
class SlotBase {
public:
    virtual ~SlotBase() = default;
    virtual void invoke(Args...) = 0;
    virtual bool alive() const noexcept = 0;
};

template<typename F, typename... Args>
class FreeSlot final : public SlotBase<Args...> {
    F func_;
    std::atomic<bool> alive_{true};

public:
    template<typename U,
        typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, FreeSlot>>>
    explicit FreeSlot(U&& f) : func_(std::forward<U>(f)) {}

    void invoke(Args... args) override {
        if (alive_.load(std::memory_order_acquire)) {
            func_(std::forward<Args>(args)...);
        }
    }

    bool alive() const noexcept override {
        return alive_.load(std::memory_order_acquire);
    }

    void disconnect() noexcept { alive_.store(false, std::memory_order_release); }
};

template<typename C, typename R, typename... MArgs>
class MemberSlot final : public SlotBase<MArgs...> {
    C* obj_;
    R (C::*method_)(MArgs...);
    std::atomic<bool> alive_{true};

public:
    MemberSlot(C* obj, R(C::*m)(MArgs...)) : obj_(obj), method_(m) {}

    void invoke(MArgs... args) override {
        if (alive_.load(std::memory_order_acquire) && obj_) {
            (obj_->*method_)(std::forward<MArgs>(args)...);
        }
    }

    bool alive() const noexcept override {
        return alive_.load(std::memory_order_acquire) && obj_ != nullptr;
    }

    void disconnect() noexcept { alive_.store(false, std::memory_order_release); }
};

}  // namespace detail

// ============================================================================
//  Connection — handle to a connected slot
// ============================================================================

class Connection {
    friend class ScopedConnection;

public:
    // Internal control block — exposed for Signal template to use
    struct Control {
        std::atomic<bool> connected{true};
        std::function<void()> disconnect_fn;
    };

    Connection() noexcept = default;
    explicit Connection(std::shared_ptr<Control> ctrl) noexcept : ctrl_(std::move(ctrl)) {}

    Connection(const Connection&) = default;
    Connection& operator=(const Connection&) = default;
    Connection(Connection&&) noexcept = default;
    Connection& operator=(Connection&&) noexcept = default;

    void disconnect() {
        if (auto c = ctrl_) {
            bool expected = true;
            if (c->connected.compare_exchange_strong(expected, false,
                    std::memory_order_acq_rel)) {
                if (c->disconnect_fn) c->disconnect_fn();
            }
        }
    }

    [[nodiscard]] bool connected() const noexcept {
        return ctrl_ && ctrl_->connected.load(std::memory_order_acquire);
    }

    explicit operator bool() const noexcept { return connected(); }

private:
    std::shared_ptr<Control> ctrl_;
};

// ============================================================================
//  ScopedConnection — RAII wrapper
// ============================================================================

class ScopedConnection {
public:
    ScopedConnection() noexcept = default;
    explicit ScopedConnection(Connection c) noexcept : conn_(std::move(c)) {}

    ScopedConnection(const ScopedConnection&) = delete;
    ScopedConnection& operator=(const ScopedConnection&) = delete;

    ScopedConnection(ScopedConnection&&) noexcept = default;
    ScopedConnection& operator=(ScopedConnection&&) noexcept = default;

    ~ScopedConnection() { conn_.disconnect(); }

    void disconnect() { conn_.disconnect(); }
    [[nodiscard]] bool connected() const noexcept { return conn_.connected(); }
    explicit operator bool() const noexcept { return connected(); }
    Connection& connection() noexcept { return conn_; }
    const Connection& connection() const noexcept { return conn_; }

private:
    Connection conn_;
};

// ============================================================================
//  Signal — the broadcaster
// ============================================================================

template<typename... Args>
class Signal {
public:
    Signal() = default;
    explicit Signal(AsyncDispatcher* dispatcher) noexcept : dispatcher_(dispatcher) {}
    ~Signal() { disconnectAll(); }

    Signal(const Signal&) = delete;
    Signal& operator=(const Signal&) = delete;

    Signal(Signal&&) = default;
    Signal& operator=(Signal&&) = default;

    // ---------------------------------------------------------------------
    //  connect — free callable (lambda, functor, function pointer)
    // ---------------------------------------------------------------------
    template<typename F,
        typename = std::enable_if_t<
            std::is_invocable_v<std::decay_t<F>, Args...> &&
            !std::is_member_function_pointer_v<std::decay_t<F>>
        >>
    Connection connect(F&& f) {
        using SlotType = detail::FreeSlot<std::decay_t<F>, Args...>;
        auto slot = std::make_shared<SlotType>(std::forward<F>(f));
        auto ctrl = std::make_shared<Connection::Control>();

        ctrl->disconnect_fn = [weak = std::weak_ptr<SlotType>(slot)]() {
            if (auto s = weak.lock()) s->disconnect();
        };

        std::lock_guard<std::mutex> lk(mutex_);
        slots_.push_back({slot, ctrl});
        return Connection(ctrl);
    }

    // ---------------------------------------------------------------------
    //  connect — member function pointer
    // ---------------------------------------------------------------------
    template<typename C, typename R, typename... MArgs,
        typename = std::enable_if_t<
            sizeof...(MArgs) == sizeof...(Args) &&
            (std::is_same_v<std::decay_t<MArgs>, std::decay_t<Args>> && ...)
        >>
    Connection connect(C* obj, R(C::*method)(MArgs...)) {
        using SlotType = detail::MemberSlot<C, R, MArgs...>;
        auto slot = std::make_shared<SlotType>(obj, method);
        auto ctrl = std::make_shared<Connection::Control>();

        ctrl->disconnect_fn = [weak = std::weak_ptr<SlotType>(slot)]() {
            if (auto s = weak.lock()) s->disconnect();
        };

        std::lock_guard<std::mutex> lk(mutex_);
        slots_.push_back({slot, ctrl});
        return Connection(ctrl);
    }

    // ---------------------------------------------------------------------
    //  connect_scoped — returns ScopedConnection
    // ---------------------------------------------------------------------
    template<typename... ConnectArgs>
    ScopedConnection connect_scoped(ConnectArgs&&... args) {
        return ScopedConnection(connect(std::forward<ConnectArgs>(args)...));
    }

    // ---------------------------------------------------------------------
    //  disconnect
    // ---------------------------------------------------------------------
    void disconnect(const Connection& c) {
        const_cast<Connection&>(c).disconnect();
    }

    void disconnectAll() {
        std::lock_guard<std::mutex> lk(mutex_);
        for (auto& item : slots_) {
            auto& ctrl = item.second;
            ctrl->connected.store(false, std::memory_order_release);
        }
        slots_.clear();
    }

    // ---------------------------------------------------------------------
    //  emit — synchronous
    // ---------------------------------------------------------------------
    void emit(Args... args) const {
        using SlotPtr = std::shared_ptr<detail::SlotBase<Args...>>;
        using CtrlPtr = std::shared_ptr<Connection::Control>;
        std::vector<std::pair<SlotPtr, CtrlPtr>> snapshot;

        {
            std::lock_guard<std::mutex> lk(mutex_);
            snapshot = slots_;
        }

        for (auto& item : snapshot) {
            auto& slot = item.first;
            auto& ctrl = item.second;
            if (ctrl->connected.load(std::memory_order_acquire) && slot->alive()) {
                slot->invoke(args...);
            }
        }
    }

    // ---------------------------------------------------------------------
    //  emitAsync — async via AsyncDispatcher
    // ---------------------------------------------------------------------
    void emitAsync(Args... args) const {
        if (dispatcher_) {
            using SlotPtr = std::shared_ptr<detail::SlotBase<Args...>>;
            using CtrlPtr = std::shared_ptr<Connection::Control>;
            auto snap = std::make_shared<std::vector<std::pair<SlotPtr, CtrlPtr>>>();
            {
                std::lock_guard<std::mutex> lk(mutex_);
                *snap = slots_;
            }
            auto tuple = std::make_tuple(std::move(args)...);
            dispatcher_->post([snap, tup = std::move(tuple)]() mutable {
                for (auto& item : *snap) {
                    auto& slot = item.first;
                    auto& ctrl = item.second;
                    if (ctrl->connected.load(std::memory_order_acquire) && slot->alive()) {
                        std::apply([&slot](auto&&... a) {
                            slot->invoke(std::forward<decltype(a)>(a)...);
                        }, std::move(tup));
                    }
                }
            });
        } else {
            emit(std::forward<Args>(args)...);
        }
    }

    // ---------------------------------------------------------------------
    //  Accessors
    // ---------------------------------------------------------------------
    void setDispatcher(AsyncDispatcher* d) noexcept { dispatcher_ = d; }
    [[nodiscard]] AsyncDispatcher* dispatcher() const noexcept { return dispatcher_; }
    [[nodiscard]] std::size_t slotCount() const {
        std::lock_guard<std::mutex> lk(mutex_);
        return slots_.size();
    }

private:
    using SlotPtr = std::shared_ptr<detail::SlotBase<Args...>>;
    mutable std::mutex mutex_;
    std::vector<std::pair<SlotPtr, std::shared_ptr<Connection::Control>>> slots_;
    AsyncDispatcher* dispatcher_{nullptr};
};

// ============================================================================
//  connect Signal → Signal
// ============================================================================

template<typename... SrcArgs, typename... DstArgs,
    typename = std::enable_if_t<sizeof...(SrcArgs) == sizeof...(DstArgs)>,
    typename = std::enable_if_t<(std::is_same_v<std::decay_t<SrcArgs>, std::decay_t<DstArgs>> && ...)>>
Connection connect(Signal<SrcArgs...>& src, Signal<DstArgs...>& dst) {
    return src.connect([&dst](DstArgs... args) { dst.emit(args...); });
}

}  // namespace signalslot

#endif  // SIGNALSLOT_HPP
