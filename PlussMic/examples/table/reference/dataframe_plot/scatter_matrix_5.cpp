#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto metrics = DataFrame({
      {"revenue",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}))},
      {"cost",      Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0, 85.0}))},
      {"headcount", Shelf(pluss::make_series({12.0, 14.0, 11.0, 16.0, 15.0}))},
  });
  ScatterMatrixPlotOptions density_diag;
  density_diag.pair.diag_kind = pluss::pl::flash::PairPlotDiagKind::Density;

  auto chart = metrics.plot().scatter_matrix({}, density_diag);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
