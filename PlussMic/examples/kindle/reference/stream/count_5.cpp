#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << "count: " << data.count(false).to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "numbers: " << e.message() << "\n";
  }
  return 0;
}
