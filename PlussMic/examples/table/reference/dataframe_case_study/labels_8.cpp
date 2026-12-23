#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({3, 5, 8, 13}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "D"})));
  Shelf keys(pluss::make_note({"A", "D"}));
  auto from_shelf = frame.case_study().labels(keys).features({"v"});
  std::cout << from_shelf; std::cout << "\n";
  return 0;
}
