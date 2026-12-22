#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto base = Locus({
      {"readings", Catalog({{"id", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}})},
  });
  locus::TableMeta meta;
  meta.primary_key = {"id"};
  const auto data = base.meta("readings", meta);
  std::cout << std::boolalpha << (data.validate_keys("readings")) << "\n";
  return 0;
}
