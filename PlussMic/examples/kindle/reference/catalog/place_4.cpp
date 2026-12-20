#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
      {"b", Stream(pluss::make_series({3.0, 4.0}))},
      {"c", Stream(pluss::make_series({5.0, 6.0}))},
  });
  std::cout << data.place("a", "c", true) << "\n";
  return 0;
}
