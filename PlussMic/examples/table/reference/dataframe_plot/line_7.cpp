#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  LinePlotOptions line_options;
  line_options.alpha = 0.85;
  line_options.line_width = 2.5;
  line_options.y_limit_method = pluss::pl::LimitMethod::Tight;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  auto chart = sales.plot().line("month", {"amount", "cost"}, line_options);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
