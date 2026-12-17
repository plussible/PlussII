#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.bottom(-1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
