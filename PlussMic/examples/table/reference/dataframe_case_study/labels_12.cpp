#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({3, 5, 8, 13}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "D"})));
  auto empty = frame.case_study().labels(std::initializer_list<std::string_view>{});
  std::cout << "shape=" << empty.ncases() << "x" << empty.nfeatures() << "\n";
  return 0;
}
