#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  pluss::table::DataFrame::CombineSpec spec;
  spec.op = pluss::table::DataFrame::CombineOp::Features;
  spec.overwrite = false;
  std::cout << people.combine(more, spec) << "\n";
  return 0;
}
