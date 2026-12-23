#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  std::vector<std::string_view> names{"midterm", "final"};
  auto chart = scores.plot().box(names);
  chart.save_pdf("scores_box.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
