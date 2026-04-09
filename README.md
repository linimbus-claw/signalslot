# SignalSlot - C++17 Signal/Slot Mechanism

A Qt-like signal-slot mechanism implemented in pure C++17 with:
- ✅ **Strong type matching** - Type-safe signal/slot connections
- ✅ **Compile-time type checking** - Catch type mismatches at compile time
- ✅ **Async-safe dispatch** - Thread-safe signal emission and slot invocation
- ✅ **Automatic disconnection** - Slots are automatically disconnected when objects are destroyed
- ✅ **No external dependencies** - Pure C++17, header-only

## Features

### 1. Compile-Time Type Safety

```cpp
Signal<int, std::string> signal;

// Only slots matching the signature can connect
signal.connect([](int a, std::string b) {
    std::cout << "Received: " << a << ", " << b << std::endl;
});
```

### 2. Connection Management

```cpp
auto conn = signal.connect(handler);  // Returns a Connection object
conn.disconnect();                     // Manual disconnect
signal.disconnectAll();               // Disconnect all slots
```

### 3. Async-Safe Dispatch

```cpp
AsyncDispatcher dispatcher;            // Create a dispatcher
dispatcher.start();                    // Start the dispatch thread

Signal<int> asyncSignal(&dispatcher);   // Associate signal with dispatcher
asyncSignal.emit(42);                  // Slot will be called in dispatcher's thread
```

### 4. Automatic Disconnection via Scoped Connections

```cpp
{
    auto conn = signal.connect_scoped([](int v) { /* ... */ });
    // Automatically disconnected when 'conn' goes out of scope
}
```

### 5. Object-Bound Slots with Lifetime Management

```cpp
class Receiver {
public:
    void onEvent(int value) { std::cout << value << std::endl; }
};

auto* receiver = new Receiver;
signal.connect(receiver, &Receiver::onEvent);  // Auto-disconnect when receiver deleted
delete receiver;  // All connections to this receiver are automatically disconnected
```

## Installation

### Header-Only

Copy the `include/` directory to your project and add to your include path:

```cmake
target_include_directories(your_project PRIVATE ${SIGNALSLOT_INCLUDE_DIR})
```

### CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    signalslot
    GIT_REPOSITORY https://github.com/linimbus-claw/signalslot.git
    GIT_TAG main
)
FetchContent_MakeAvailable(signalslot)
target_link_libraries(your_project PRIVATE signalslot::signalslot)
```

## Quick Start

```cpp
#include "signalslot/signalslot.hpp"
#include <iostream>

int main() {
    using namespace signalslot;

    Signal<int, std::string> signal;

    // Connect a lambda
    signal.connect([](int id, const std::string& msg) {
        std::cout << "Lambda: " << id << " - " << msg << std::endl;
    });

    // Emit the signal
    signal.emit(1, "Hello, World!");

    return 0;
}
```

## Architecture

### Core Components

1. **Signal\<Args\>** - The signal emitter that stores connected slots
2. **Slot\<R(Args)\>** - Type-erased wrapper for callable objects
3. **Connection** - RAII handle for managing a single connection
4. **ScopedConnection** - Automatically disconnects on destruction
5. **AsyncDispatcher** - Thread-safe dispatcher for async slot invocation

### Type Safety

The system uses template metaprogramming to ensure:
- Signal and slot signatures must match exactly at compile time
- Invalid connections result in compile errors
- No runtime type checking overhead

### Thread Safety

- Signal emission is thread-safe (uses atomic operations)
- Connection/disconnection is thread-safe
- AsyncDispatcher uses a lock-free queue for efficient dispatch
- Slots are always invoked in the dispatcher's thread when async

## API Reference

### Signal\<T...\>

```cpp
template<typename... Args>
class Signal {
public:
    Signal() = default;
    ~Signal();

    Connection connect(FuncType slot);
    Connection connect(Object* obj, MethodType method);
    ScopedConnection connect_scoped(FuncType slot);
    void disconnect(Connection& conn);
    void disconnectAll();
    void emit(Args... args);
};
```

### Connection

```cpp
class Connection {
public:
    Connection() = default;
    ~Connection();
    Connection(Connection&&) noexcept;
    Connection& operator=(Connection&&) noexcept;
    
    bool isConnected() const;
    void disconnect();
};
```

### AsyncDispatcher

```cpp
class AsyncDispatcher {
public:
    AsyncDispatcher();
    ~AsyncDispatcher();
    
    void start();
    void stop();
    bool isRunning() const;
};
```

## Requirements

- C++17 or later
- CMake 3.14+ (for building examples)
- pthread support (Linux/macOS)

## License

MIT License
