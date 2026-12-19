#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"a", "b", "c", "d", "e"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
  });
  std::cout << data.corr() << "\n";
  return 0;
}
