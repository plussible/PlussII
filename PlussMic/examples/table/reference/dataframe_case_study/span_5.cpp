#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  auto reversed = frame.case_study().span("D", "A");
  std::cout << "ncases=" << reversed.ncases() << "\n";
  return 0;
}
