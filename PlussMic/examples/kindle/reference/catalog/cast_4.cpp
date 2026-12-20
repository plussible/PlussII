#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  pluss::table::ShelfCastOptions options;
  options.series_dtype = pluss::ScalarType::Int64;
  std::cout << data.cast(pluss::table::ShelfCastTarget::Series, options) << "\n";
  return 0;
}
