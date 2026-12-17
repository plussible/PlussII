#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto none = data.filter(pluss::make_series({false, false, false, false, false}));
  if (none.empty()) std::cout << "nothing to reduce\n";
  return 0;
}
