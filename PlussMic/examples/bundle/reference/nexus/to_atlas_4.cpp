#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"first", DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}, {"b", Shelf(pluss::make_series({3.0, 4.0}))}})},
      {"second", DataFrame({{"a", Shelf(pluss::make_series({5.0, 6.0}))}, {"b", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  const std::vector<std::string_view> keys{"first"};
  const auto atlas = data.to_atlas(pluss::RangeView<std::string_view>(keys));
  std::cout << atlas.depth() << "\n";
  return 0;
}
