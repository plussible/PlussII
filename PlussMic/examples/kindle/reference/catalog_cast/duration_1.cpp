#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"ns", Stream(pluss::make_note({"1000000000", "2000"}))}, {"n", Stream(pluss::make_series(std::vector<std::int64_t>{5, 6}))}});
  std::cout << data.cast().duration() << "\n";
  return 0;
}
