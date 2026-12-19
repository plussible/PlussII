#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({false, false, false}))},
      {"b", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.shownull(pluss::kindle::Axis::Entry, true) << "\n";
  return 0;
}
