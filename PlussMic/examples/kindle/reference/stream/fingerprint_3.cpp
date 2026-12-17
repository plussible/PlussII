#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto other = Stream(pluss::make_series({3.0, 1.0, 4.0}));
  std::cout << std::boolalpha << (data.fingerprint() == other.fingerprint()) << "\n";
  return 0;
}
