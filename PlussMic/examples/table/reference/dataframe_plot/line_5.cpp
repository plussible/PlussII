#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  std::vector<std::string_view> y_names{"amount", "cost"};
  auto chart = sales.plot().line("month", y_names);
  chart.save_pdf("monthly_lines.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
