#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Std) << "\n";std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Var) << "\n";
  return 0;
}
