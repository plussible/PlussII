#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  std::vector<double> many_values;
  for (int i = 0; i < 30; ++i) {
    many_values.push_back(100.0 + i);
  }

  auto big = DataFrame({
      {"value", Shelf(pluss::make_series(many_values))},
  });

  BriefPlotOptions capped;
  capped.max_cases = 5;

  auto chart = big.plot().brief({}, capped);
  chart.save_pdf("big_brief.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
