#include <pluss/pluss.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const std::vector<std::pair<std::string, pluss::table::ShelfBinaryCompareOp>> ops = {{"Eq", pluss::table::ShelfBinaryCompareOp::Eq}, {"Ne", pluss::table::ShelfBinaryCompareOp::Ne}, {"Lt", pluss::table::ShelfBinaryCompareOp::Lt}, {"Le", pluss::table::ShelfBinaryCompareOp::Le}, {"Gt", pluss::table::ShelfBinaryCompareOp::Gt}, {"Ge", pluss::table::ShelfBinaryCompareOp::Ge}};
  for (const auto& [name, op] : ops) {
    std::cout << name << ": " << data.compare(5.0, op).tabelize().to_string() << "\n";
  }
  return 0;
}
