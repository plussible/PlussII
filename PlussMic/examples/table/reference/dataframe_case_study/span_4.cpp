#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  Shelf begin(pluss::make_note({"A"}));
  Shelf end(pluss::make_note({"C"}));
  auto computed = frame.case_study().span(begin, end).features({"v"});
  std::cout << computed; std::cout << "\n";
  return 0;
}
