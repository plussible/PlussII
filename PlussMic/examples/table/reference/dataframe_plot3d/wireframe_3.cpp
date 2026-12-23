#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0, 30.0, 30.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 12.0, 0.0, 12.0, 0.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 16.5, 12.0, 12.5}))},
  });
  Wireframe3DPlotOptions options;
  options.trace.preset = pluss::pl::flash::TracePreset3D::Wireframe;

  auto chart = readings.plot3d().wireframe("hour", "depth_m", "temp_c", DataFrame::GroupOp::Mean, options);
  chart.save_pdf("temp_wireframe_styled.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
