#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"readings", DataFrame({{"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}})},
  });
  pluss::bundle::nexus::TableMeta meta;
  meta.primary_key = {"id"};
  const auto data = base.meta("readings", meta);
  std::cout << std::boolalpha << (data.validate_keys("readings")) << "\n";
  return 0;
}
