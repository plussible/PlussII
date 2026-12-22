#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"ns", Stream(pluss::make_series(std::vector<std::int64_t>{1000000000, 5000000000}))}}),
  });
  std::cout << data.cast(pluss::table::ShelfCastTarget::Duration) << "\n";
  return 0;
}
