#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0}));
  const auto tagged = data.with_meta({{"unit", "kg"}, {"source", "scale"}});
  std::cout << *tagged.meta("source") << "\n";
  return 0;
}
