#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto labeled_spend = Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}))
                            .label().set(Shelf(pluss::make_note({"eng", "sales", "support", "marketing"})));

  auto chart = labeled_spend.plot().pie();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
