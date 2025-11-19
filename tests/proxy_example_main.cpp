// Complete msft-proxy usage examples
// Adapted from proxy_dispatch_tests.cpp

#include <iostream>
#include <memory>
#include <proxy/proxy.h>
#include <string>

// ============================================================
// Example 1: Basic Operator Overloading - Arithmetic Operations
// ============================================================
void example_arithmetic_operators() {
  std::cout << "\n=== Example 1: Arithmetic Operators ===\n";

  // Define a facade that supports +, -, *, / operations
  struct ArithmeticFacade
      : pro::facade_builder ::add_convention<
            pro::operator_dispatch<"+">, int(),
            int(int)>::add_convention<pro::operator_dispatch<"-">, int(),
                                      int(int)>::
            add_convention<pro::operator_dispatch<"*">, int(int)>::
                add_convention<pro::operator_dispatch<"/">, int(int)>::build {};

  int value = 42;
  pro::proxy<ArithmeticFacade> p = &value;

  std::cout << "Original value: " << value << "\n";
  std::cout << "Unary +: " << +*p << "\n";
  std::cout << "Unary -: " << -*p << "\n";
  std::cout << "Addition (42 + 10): " << (*p + 10) << "\n";
  std::cout << "Subtraction (42 - 10): " << (*p - 10) << "\n";
  std::cout << "Multiplication (42 * 2): " << (*p * 2) << "\n";
  std::cout << "Division (42 / 6): " << (*p / 6) << "\n";
}

// ============================================================
// Example 2: Increment/Decrement Operators (requires rtti skill)
// ============================================================
void example_increment_operators() {
  std::cout << "\n=== Example 2: Increment/Decrement Operators ===\n";

  struct IncrementFacade
      : pro::facade_builder ::add_convention<pro::operator_dispatch<"++">,
                                             void(), int(int)>::
            add_convention<pro::operator_dispatch<"--">, void(),
                           int(int)>::add_skill<pro::skills::rtti>::build {};

  int counter = 10;
  pro::proxy<IncrementFacade> p = &counter;

  std::cout << "Initial value: " << counter << "\n";

  // Pre-increment
  ++*p;
  std::cout << "Pre-increment ++: " << counter << "\n";

  // Post-increment (returns old value)
  int old_val = (*p)++;
  std::cout << "Post-increment ++ returned: " << old_val << ", new value: " << counter << "\n";

  // Pre-decrement
  --*p;
  std::cout << "Pre-decrement --: " << counter << "\n";

  // Post-decrement (returns old value)
  old_val = (*p)--;
  std::cout << "Post-decrement -- returned: " << old_val << ", new value: " << counter << "\n";
}

// ============================================================
// Example 3: Comparison Operators
// ============================================================
void example_comparison_operators() {
  std::cout << "\n=== Example 3: Comparison Operators ===\n";

  struct ComparisonFacade
      : pro::facade_builder ::add_convention<
            pro::operator_dispatch<"==">,
            bool(int)>::add_convention<pro::operator_dispatch<"!=">,
                                       bool(int)>::
            add_convention<pro::operator_dispatch<"<">, bool(int)>::
                add_convention<pro::operator_dispatch<">">, bool(int)>::
                    add_convention<pro::operator_dispatch<"<=">, bool(int)>::
                        add_convention<pro::operator_dispatch<">=">,
                                       bool(int)>::build {};

  int value = 42;
  pro::proxy<ComparisonFacade> p = &value;

  std::cout << "Value: " << value << "\n";
  std::cout << "== 42: " << (*p == 42) << "\n";
  std::cout << "!= 42: " << (*p != 42) << "\n";
  std::cout << "< 50: " << (*p < 50) << "\n";
  std::cout << "> 30: " << (*p > 30) << "\n";
  std::cout << "<= 42: " << (*p <= 42) << "\n";
  std::cout << ">= 42: " << (*p >= 42) << "\n";
}

// ============================================================
// Example 4: Bitwise Operators
// ============================================================
void example_bitwise_operators() {
  std::cout << "\n=== Example 4: Bitwise Operators ===\n";

  struct BitwiseFacade
      : pro::facade_builder ::add_convention<
            pro::operator_dispatch<"&">,
            int(int)>::add_convention<pro::operator_dispatch<"|">, int(int)>::
            add_convention<pro::operator_dispatch<"^">, int(int)>::
                add_convention<pro::operator_dispatch<"~">, int()>::
                    add_convention<pro::operator_dispatch<"<<">, int(int)>::
                        add_convention<pro::operator_dispatch<">>">,
                                       int(int)>::build {};

  int value = 0b1100; // 12 in binary
  pro::proxy<BitwiseFacade> p = &value;

  std::cout << "Original value (binary 1100): " << value << "\n";
  std::cout << "Bitwise NOT ~: " << ~*p << "\n";
  std::cout << "Bitwise AND & 0b1010: " << (*p & 0b1010) << "\n";
  std::cout << "Bitwise OR | 0b0011: " << (*p | 0b0011) << "\n";
  std::cout << "Bitwise XOR ^ 0b1111: " << (*p ^ 0b1111) << "\n";
  std::cout << "Left shift << 2: " << (*p << 2) << "\n";
  std::cout << "Right shift >> 2: " << (*p >> 2) << "\n";
}

// ============================================================
// Example 5: Logical Operators and Subscript Access
// ============================================================
void example_logical_and_subscript() {
  std::cout << "\n=== Example 5: Logical Operators and Subscript Access ===\n";

  // Logical operations
  struct LogicalFacade
      : pro::facade_builder ::add_convention<pro::operator_dispatch<"&&">,
                                             bool(bool)>::
            add_convention<pro::operator_dispatch<"||">, bool(bool)>::
                add_convention<pro::operator_dispatch<"!">, bool()>::build {};

  bool flag = true;
  pro::proxy<LogicalFacade> p1 = &flag;

  std::cout << "Boolean value: " << flag << "\n";
  std::cout << "Logical NOT !: " << !*p1 << "\n";
  std::cout << "&& true: " << (*p1 && true) << "\n";
  std::cout << "|| false: " << (*p1 || false) << "\n";

  // Subscript access
  struct SubscriptFacade
      : pro::facade_builder ::add_convention<pro::operator_dispatch<"[]">,
                                             int&(std::size_t)>::build {};

  int arr[] = {10, 20, 30, 40, 50};
  pro::proxy<SubscriptFacade> p2 = &arr;

  std::cout << "\nArray access:\n";
  std::cout << "arr[0]: " << (*p2)[0] << "\n";
  std::cout << "arr[2]: " << (*p2)[2] << "\n";
  std::cout << "arr[4]: " << (*p2)[4] << "\n";
}

// ============================================================
// Example 6: Compound Assignment Operators
// ============================================================
void example_compound_assignment() {
  std::cout << "\n=== Example 6: Compound Assignment Operators ===\n";

  struct CompoundFacade
      : pro::facade_builder ::add_convention<
            pro::operator_dispatch<"+=">,
            int&(int)>::add_convention<pro::operator_dispatch<"-=">,
                                       int&(int)>::
            add_convention<pro::operator_dispatch<"*=">, int&(int)>::
                add_convention<pro::operator_dispatch<"/=">, int&(int)>::build {
  };

  int value = 100;
  pro::proxy<CompoundFacade> p = &value;

  std::cout << "Initial value: " << value << "\n";

  *p += 50;
  std::cout << "+= 50: " << value << "\n";

  *p -= 30;
  std::cout << "-= 30: " << value << "\n";

  *p *= 2;
  std::cout << "*= 2: " << value << "\n";

  *p /= 4;
  std::cout << "/= 4: " << value << "\n";
}

// ============================================================
// Example 7: Function Call Operator (Functor)
// ============================================================
void example_function_call() {
  std::cout << "\n=== Example 7: Function Call Operator ===\n";

  struct CallableFacade
      : pro::facade_builder ::add_convention<pro::operator_dispatch<"()">,
                                             int(int, int)>::build {};

  // Lambda as callable object
  auto multiplier = [](int a, int b) { return a * b; };
  pro::proxy<CallableFacade> p = &multiplier;

  std::cout << "Call lambda(6, 7): " << (*p)(6, 7) << "\n";

  // Regular function object
  struct Adder {
    int operator()(int a, int b) const { return a + b; }
  };

  Adder adder;
  pro::proxy<CallableFacade> p2 = &adder;
  std::cout << "Call adder(10, 20): " << (*p2)(10, 20) << "\n";
}

// ============================================================
// Example 8: Stream Output Operator (Free Function Form)
// ============================================================
void example_stream_output() {
  std::cout << "\n=== Example 8: Stream Output Operator ===\n";

  struct PrintableFacade
      : pro::facade_builder ::add_convention<pro::operator_dispatch<"<<", true>,
                                             std::ostream&(
                                                 std::ostream&)>::build {};

  int value = 42;
  pro::proxy<PrintableFacade> p = &value;

  std::cout << "Output integer: " << *p << "\n";

  std::string text = "Hello, Proxy!";
  pro::proxy<PrintableFacade> p2 = &text;
  std::cout << "Output string: " << *p2 << "\n";
}

// ============================================================
// Example 9: Polymorphic Behavior - Different Types Share Same Facade
// ============================================================
void example_polymorphic_behavior() {
  std::cout << "\n=== Example 9: Polymorphic Behavior ===\n";

  struct DrawableFacade
      : pro::facade_builder ::add_convention<pro::operator_dispatch<"()">,
                                             void()>::build {};

  struct Circle {
    void operator()() const { std::cout << "  Drawing circle\n"; }
  };

  struct Rectangle {
    void operator()() const { std::cout << "  Drawing rectangle\n"; }
  };

  struct Triangle {
    void operator()() const { std::cout << "  Drawing triangle\n"; }
  };

  Circle circle;
  Rectangle rect;
  Triangle tri;

  // Same proxy type can point to different objects
  pro::proxy<DrawableFacade> shapes[] = {&circle, &rect, &tri};

  std::cout << "Drawing all shapes:\n";
  for (auto& shape : shapes) {
    (*shape)();
  }
}

// ============================================================
// Main Function
// ============================================================
int main() {
  std::cout << "========================================\n";
  std::cout << "Microsoft Proxy Library Usage Examples\n";
  std::cout << "========================================\n";

  example_arithmetic_operators();
  example_increment_operators();
  example_comparison_operators();
  example_bitwise_operators();
  example_logical_and_subscript();
  example_compound_assignment();
  example_function_call();
  example_stream_output();
  example_polymorphic_behavior();

  std::cout << "\n========================================\n";
  std::cout << "All examples completed!\n";
  std::cout << "========================================\n";

  return 0;
}
