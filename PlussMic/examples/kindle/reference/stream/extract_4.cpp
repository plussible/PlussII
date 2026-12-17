#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.extract("([0-9]+)").to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extract: " << e.message() << "\n";
  }
  return 0;
}
