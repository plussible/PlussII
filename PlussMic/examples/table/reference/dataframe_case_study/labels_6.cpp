#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({3, 5, 8, 13}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "D"})));
  auto reordered = frame.case_study().labels({"D", "A"});
  std::cout << reordered; std::cout << "\n";
  return 0;
}
