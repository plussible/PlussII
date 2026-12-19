#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  auto copy = data.copy();
  copy.rename_("score", "points");
  std::cout << data.keys()[0] << " " << copy.keys()[0] << "\n";
  return 0;
}
