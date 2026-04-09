/**
 * @file main_basic.cpp
 * @brief Basic signal/slot usage demonstration
 */

#include "signalslot/signalslot.hpp"
#include <iostream>
#include <string>

// Define some signals
signalslot::Signal<int> onClick;
signalslot::Signal<const std::string&> onMessage;

void freeFunction(int value) {
    std::cout << "[Free Function] Received: " << value << std::endl;
}

class Button {
public:
    signalslot::Signal<> clicked;
    
    void click() {
        std::cout << "Button clicked!" << std::endl;
        clicked.emit();
    }
};

class Receiver {
public:
    void handleInt(int v) {
        std::cout << "[Receiver] handleInt: " << v << std::endl;
    }

    void handleString(const std::string& s) {
        std::cout << "[Receiver] handleString: " << s << std::endl;
    }
};

int main() {
    std::cout << "=== Basic Signal/Slot Demo ===" << std::endl;

    // 1. Connect lambda
    auto conn1 = onClick.connect([](int value) {
        std::cout << "[Lambda] Received: " << value << std::endl;
    });

    // 2. Connect free function
    auto conn2 = onClick.connect(freeFunction);

    // 3. Connect member function
    Receiver receiver;
    auto conn3 = onClick.connect(&receiver, &Receiver::handleInt);

    // 4. Emit signal
    std::cout << "\n--- Emitting onClick(42) ---" << std::endl;
    onClick.emit(42);

    // 5. Test scoped connection
    std::cout << "\n--- Testing ScopedConnection ---" << std::endl;
    {
        auto scoped = onClick.connect_scoped([](int v) {
            std::cout << "[Scoped] Will be disconnected: " << v << std::endl;
        });
        onClick.emit(100);
    }  // scoped goes out of scope, auto-disconnect

    std::cout << "\n--- Emitting after scoped disconnect ---" << std::endl;
    onClick.emit(200);

    // 6. Test Connection management
    std::cout << "\n--- Connection management ---" << std::endl;
    std::cout << "conn1 connected: " << conn1.connected() << std::endl;
    conn1.disconnect();
    std::cout << "conn1 after disconnect: " << conn1.connected() << std::endl;

    // 7. Test string signal
    std::cout << "\n--- String signal test ---" << std::endl;
    auto conn4 = onMessage.connect([](const std::string& msg) {
        std::cout << "[onMessage] " << msg << std::endl;
    });
    onMessage.emit("Hello, World!");

    // 8. Test Button signal
    std::cout << "\n--- Button signal test ---" << std::endl;
    Button btn;
    btn.clicked.connect([]() { std::cout << "Button was clicked!" << std::endl; });
    btn.click();

    // 9. Disconnect all
    std::cout << "\n--- Disconnect all ---" << std::endl;
    std::cout << "Slot count before disconnectAll: " << onClick.slotCount() << std::endl;
    onClick.disconnectAll();
    std::cout << "Slot count after disconnectAll: " << onClick.slotCount() << std::endl;

    std::cout << "\n=== Demo Complete ===" << std::endl;
    return 0;
}