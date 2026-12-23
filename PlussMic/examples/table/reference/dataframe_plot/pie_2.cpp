#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto by_case = DataFrame({
      {"spend", Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}))},
  }, Shelf(pluss::make_note({"eng", "sales", "support", "marketing"})));

  auto chart = by_case.plot().pie("spend");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
