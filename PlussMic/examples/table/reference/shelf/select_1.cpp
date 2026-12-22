#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({45.0, 65.0, 82.0, 95.0}));
  auto is_low = scores.compare(60.0, ShelfBinaryCompareOp::Lt);
  auto is_mid = scores.compare(80.0, ShelfBinaryCompareOp::Lt);

  auto grade_f = Shelf(pluss::make_note(std::vector<std::string>{"F"}));
  auto grade_c = Shelf(pluss::make_note(std::vector<std::string>{"C"}));

  auto out = Shelf::select({is_low, is_mid}, {grade_f, grade_c}, std::string_view("A"));
  std::cout << out; std::cout << "\n";
  return 0;
}
