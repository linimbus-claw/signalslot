/**
 * @file main_multi_arg.cpp
 * @brief Multi-argument signal/slot demonstration
 */

#include "signalslot/signalslot.hpp"
#include <iostream>
#include <string>
#include <vector>

// Signal with multiple arguments
signalslot::Signal<int, const std::string&, double> onData;
signalslot::Signal<const std::vector<int>&> onList;

// Class with multi-arg slot
class DataHandler {
public:
    void process(int id, const std::string& name, double value) {
        std::cout << "DataHandler: id=" << id 
                  << ", name=" << name 
                  << ", value=" << value << std::endl;
    }

    void handleList(const std::vector<int>& items) {
        std::cout << "DataHandler: received " << items.size() << " items: ";
        for (int i : items) std::cout << i << " ";
        std::cout << std::endl;
    }
};

int main() {
    std::cout << "=== Multi-Argument Signal Demo ===" << std::endl;

    DataHandler handler;

    // Connect with lambda (type checked at compile time)
    onData.connect([](int id, const std::string& name, double value) {
        std::cout << "Lambda: id=" << id << ", name=" << name << ", value=" << value << std::endl;
    });

    // Connect with member function
    onData.connect(&handler, &DataHandler::process);

    // Emit with multiple arguments
    std::cout << "\n--- Emitting onData(1, \"test\", 3.14) ---" << std::endl;
    onData.emit(1, "test", 3.14);

    // Vector signal
    onList.connect(&handler, &DataHandler::handleList);
    onList.connect([](const std::vector<int>& v) {
        std::cout << "Lambda: sum=";
        int sum = 0;
        for (int x : v) sum += x;
        std::cout << sum << std::endl;
    });

    std::cout << "\n--- Emitting onList ---" << std::endl;
    onList.emit({1, 2, 3, 4, 5});

    std::cout << "\n=== Demo Complete ===" << std::endl;
    return 0;
}