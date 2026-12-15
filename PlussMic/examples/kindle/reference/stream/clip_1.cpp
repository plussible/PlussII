#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-4.0, 0.5, 3.0, 12.0}));
  std::cout << data.clip(0.0, 5.0).to_string() << "\n";
  return 0;
}
