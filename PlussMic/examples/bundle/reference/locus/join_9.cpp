#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"vips", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Cy"}))}, {"level", Stream(pluss::make_note({"gold", "silver"}))}})},
  });
  locus::JoinSpec spec;
  spec.keys = {{"customer_id", "customer_id"}};
  spec.right_suffix = "_vip";
  std::cout << data.join("customers", "vips", spec).keys({"customer_id", "name", "name_vip", "level"}) << "\n";
  return 0;
}
