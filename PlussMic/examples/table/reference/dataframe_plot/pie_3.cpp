#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mixed = DataFrame({
      {"category", Shelf(pluss::make_note({"A", "B", "C", "D"}))},
      {"spend",    Shelf(pluss::make_series({100.0, -50.0, 0.0, 300.0}))},
  });

  auto chart = mixed.plot().pie("spend", "category");
  chart.save_pdf("mixed_pie.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
