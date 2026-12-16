#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({true, false, true, false}), pluss::make_series({true, true, false, true}));
  const auto b = Stream(pluss::make_series({true, true, false, false}));
  std::cout << a.rand(b).to_string() << "\n";
  return 0;
}
