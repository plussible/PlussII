#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 20.0, 3.0}), pluss::make_series({true, false, true}));
  std::cout << data.clip(0.0, 5.0).to_string() << "\n";
  return 0;
}
