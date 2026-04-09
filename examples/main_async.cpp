/**
 * @file main_async.cpp
 * @brief Async-safe signal/slot demonstration
 */

#include "signalslot/signalslot.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

// Simulate an event loop in a worker thread
class Worker {
public:
    signalslot::Signal<int, const std::string&> onResult;

    Worker() : dispatcher_() {}

    void start() {
        dispatcher_.start();
        onResult.setDispatcher(&dispatcher_);
        std::cout << "Worker started" << std::endl;
    }

    void stop() {
        dispatcher_.stop();
        std::cout << "Worker stopped" << std::endl;
    }

    void doWork(int taskId, const std::string& name) {
        // This would typically run on a separate thread
        std::cout << "[Worker Thread] Processing task " << taskId << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Emit result asynchronously — slots will run on the dispatcher's thread
        onResult.emitAsync(taskId, name);
    }

private:
    signalslot::AsyncDispatcher dispatcher_;
};

int main() {
    std::cout << "=== Async Signal/Slot Demo ===" << std::endl;

    Worker worker;
    worker.start();

    // Connect a slot that will be called on the dispatcher's thread
    worker.onResult.connect([](int id, const std::string& name) {
        std::cout << "[Slot] Task " << id << " (" << name << ") completed on thread " 
                  << std::this_thread::get_id() << std::endl;
    });

    // Also test synchronous emit
    signalslot::Signal<int> syncSignal;
    syncSignal.connect([](int v) {
        std::cout << "[Sync Slot] Value: " << v << " on thread "
                  << std::this_thread::get_id() << std::endl;
    });

    std::cout << "Main thread: " << std::this_thread::get_id() << std::endl;

    std::cout << "\n--- Synchronous emit ---" << std::endl;
    syncSignal.emit(42);

    std::cout << "\n--- Async emit ---" << std::endl;
    worker.doWork(1, "First Task");
    worker.doWork(2, "Second Task");
    worker.doWork(3, "Third Task");

    // Wait for async tasks to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    worker.stop();

    // Demonstrate cross-thread emit
    std::cout << "\n--- Cross-thread safety test ---" << std::endl;
    signalslot::AsyncDispatcher crossDispatcher;
    crossDispatcher.start();
    
    signalslot::Signal<int> crossSignal(&crossDispatcher);
    std::atomic<int> callCount{0};
    
    crossSignal.connect([&callCount](int v) {
        callCount.fetch_add(1);
        std::cout << "[Cross-thread] Received: " << v << std::endl;
    });

    // Emit from multiple threads simultaneously
    std::vector<std::thread> threads;
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&crossSignal, i]() {
            crossSignal.emitAsync(i);
        });
    }

    for (auto& t : threads) t.join();
    
    // Wait for all async dispatches
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    crossDispatcher.stop();

    std::cout << "Total async calls: " << callCount.load() << std::endl;

    std::cout << "\n=== Demo Complete ===" << std::endl;
    return 0;
}