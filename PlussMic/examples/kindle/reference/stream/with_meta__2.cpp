#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto tagged = Stream(pluss::make_series({1.0}));
  tagged.with_meta_({{"unit", "kg"}, {"source", "scale"}});
  std::cout << *tagged.meta("source") << "\n";
  return 0;
}
