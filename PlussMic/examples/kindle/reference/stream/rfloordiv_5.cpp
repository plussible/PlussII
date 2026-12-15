#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, 4.0}));
  const auto out = data.rfloordiv(1.0);
  std::cout << out.to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << "\n";
  return 0;
}
