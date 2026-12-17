#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Stream(pluss::make_note({"east", "west", "east", "west"}));
  const auto table = sales.group().by(shop).agg({{"total", pluss::table::GroupOp::Sum}, {"biggest", pluss::table::GroupOp::Max}});
  std::cout << table.to_string() << "\n";
  std::cout << sales.group().by(shop).transform(pluss::table::GroupOp::Mean).to_string() << "\n";
  return 0;
}
