#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, 2.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, false).to_string() << "\n";
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, true, true).to_string() << "\n";
  return 0;
}
