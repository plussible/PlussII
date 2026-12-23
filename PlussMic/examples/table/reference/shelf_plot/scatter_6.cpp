#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));

  pluss::Series midterm_series = midterm.value();
  pluss::Series final_series = final_.value();

  auto fig = pluss::pl::studio("scores_fit");
  auto& pane = fig.pane2();
  pane.x_label("midterm").y_label("final");
  pluss::pl::flash::regplot(pane, midterm_series, final_series);

  std::cout << "traces: " << pane.trace_count() << "\n";
  return 0;
}
