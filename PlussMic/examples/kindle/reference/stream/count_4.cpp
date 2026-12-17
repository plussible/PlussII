#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto none = Stream(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  std::cout << "count: " << none.count().to_int() << "\n";
  return 0;
}
