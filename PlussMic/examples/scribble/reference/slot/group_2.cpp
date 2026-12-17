#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Slot(pluss::make_note({"east", "west", "east", "west"}));
  const auto table = sales.group().by(shop).agg({{"total", pluss::table::GroupOp::Sum}, {"biggest", pluss::table::GroupOp::Max}});
  std::cout << table << "\n";
  std::cout << sales.group().by(shop).transform(pluss::table::GroupOp::Mean) << "\n";
  return 0;
}
