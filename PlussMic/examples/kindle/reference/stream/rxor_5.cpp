#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto flags = Stream(pluss::make_series({true, false, true, false}));
  const auto numbers = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}));
  try {
    std::cout << flags.rxor(numbers).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rxor: " << e.message() << "\n";
  }
  return 0;
}
