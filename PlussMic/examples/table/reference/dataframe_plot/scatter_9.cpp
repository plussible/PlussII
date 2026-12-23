#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });

  pluss::Series midterm_series = students.features("midterm").value();
  pluss::Series final_series = students.features("final").value();

  auto fig = pluss::pl::studio("scores_fit");
  auto& pane = fig.pane2();
  pane.x_label("midterm").y_label("final");
  pluss::pl::flash::regplot(pane, midterm_series, final_series);

  std::cout << "traces: " << pane.trace_count() << "\n";
  return 0;
}
