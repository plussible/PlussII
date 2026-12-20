#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.5, 2.5}))},
      {"b", Stream(pluss::make_series({1.0, 2.0}))},
  });
  data.save_streams("catalog_streams");
  std::cout << Catalog::load_streams("catalog_streams").dtypes() << "\n";
  return 0;
}
