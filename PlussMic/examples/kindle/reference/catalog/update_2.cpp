#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, true}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  std::cout << people.update(more, false) << "\n";
  return 0;
}
