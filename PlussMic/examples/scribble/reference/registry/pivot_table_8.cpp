#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Std) << "\n";std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Var) << "\n";
  return 0;
}
