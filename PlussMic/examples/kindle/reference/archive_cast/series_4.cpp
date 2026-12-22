#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_note({"1", "2.5"}))}}),
      Catalog({{"a", Stream(pluss::make_note({"4", "8"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.series_dtype = pluss::codem::ScalarType::Float32;
  std::cout << data.cast(options).series().catalog(0).dtypes() << "\n";
  return 0;
}
