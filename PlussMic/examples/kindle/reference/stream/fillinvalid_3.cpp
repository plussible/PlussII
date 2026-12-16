#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.fillinvalid(0.0).to_string() << "\n";
  return 0;
}
