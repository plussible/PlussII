#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto numbers = Stream(pluss::make_series({1.0, 2.0}));
  const auto words = Stream(pluss::make_note({"a", "b"}));
  try {
    std::cout << numbers.lt(words).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lt: " << e.message() << "\n";
  }
  return 0;
}
