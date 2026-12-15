#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.5, 2.0, 8.0}));
  const auto back = data.log().exp();
  std::cout << back.to_string() << "\n";
  return 0;
}
