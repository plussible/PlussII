#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.fillinf(pluss::make_series({1.0, 2.0})).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillinf: " << e.message() << "\n";
  }
  return 0;
}
