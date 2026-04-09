/**
 * @file main_type_check.cpp
 * @brief Compile-time type checking demonstration
 *
 * This file demonstrates that type mismatches are caught at compile time.
 * Uncomment the broken lines to see the compile errors.
 *
 * Try uncommenting each section one at a time and observe the compile error.
 */

#include "signalslot/signalslot.hpp"
#include <iostream>
#include <string>

// Define signals with specific signatures
signalslot::Signal<int>        sigInt;
signalslot::Signal<int, int>   sigIntInt;
signalslot::Signal<double, std::string> sigDoubleString;

int main() {
    std::cout << "=== Compile-Time Type Checking Demo ===" << std::endl;
    std::cout << "This demo shows that type mismatches are caught at compile time." << std::endl;
    std::cout << "If this program compiles, all type checks passed!" << std::endl;

    // ========================================================================
    // CORRECT CONNECTIONS - These should all compile
    // ========================================================================

    std::cout << "\n--- Testing correct connections ---" << std::endl;

    // Signal<int> accepts int
    sigInt.connect([](int x) { std::cout << "sigInt lambda: " << x << std::endl; });
    sigInt.emit(42);

    // Signal<int, int> accepts two ints
    sigIntInt.connect([](int a, int b) { 
        std::cout << "sigIntInt lambda: " << a << ", " << b << std::endl; 
    });
    sigIntInt.emit(1, 2);

    // Signal<double, std::string> accepts double and string
    sigDoubleString.connect([](double d, const std::string& s) {
        std::cout << "sigDoubleString lambda: " << d << ", " << s << std::endl;
    });
    sigDoubleString.emit(3.14, "hello");

    // ========================================================================
    // COMPILE-TIME TYPE CHECKING - These would NOT compile if uncommented
    // ========================================================================

    // SECTION 1: Wrong number of arguments
    // Uncommenting the following line will cause a compile error:
    // sigInt.connect([](int a, int b) { });  // ERROR: sigInt expects 1 arg, slot has 2

    // SECTION 2: Wrong argument types
    // Uncommenting the following line will cause a compile error:
    // sigInt.connect([](std::string s) { });  // ERROR: sigInt expects int, slot has string

    // SECTION 3: Member function with wrong signature
    // class Foo { void bar(int, int) {} };
    // Foo foo;
    // sigInt.connect(&foo, &Foo::bar);  // ERROR: sigInt expects 1 int, Foo::bar takes 2 ints

    // SECTION 4: Signal-to-signal type mismatch
    // sigInt.connect([](double d) { });  // ERROR: int cannot convert to double in this context

    std::cout << "\n--- Type checking passed! ---" << std::endl;
    std::cout << "All connections were type-checked at compile time." << std::endl;
    std::cout << "No runtime overhead for type checking!" << std::endl;

    // ========================================================================
    // DEMONSTRATION: How type checking actually works
    // ========================================================================

    std::cout << "\n--- Demonstrating type trait mechanism ---" << std::endl;
    
    // The Signal::connect uses std::is_invocable to check at compile time:
    // template <typename F,
    //           typename = std::enable_if_t<std::is_invocable_v<F, Args...>>>
    // Connection connect(F&& f);
    
    // This means:
    // - If F cannot be called with (Args...), compilation fails
    // - Error messages point directly to the invalid connection
    
    // You can verify this yourself by uncommenting the broken examples above!

    std::cout << "\n=== All Type Checks Passed ===" << std::endl;
    return 0;
}