#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto p = pluss::make_series({100000.0, 150000.0, 200000.0, 300000.0});
  const auto t = thermo::temp(SeriesQuantity<common::Pressure>::from_si(p), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.02, 0.02, 0.02, 0.02})), SeriesQuantity<common::Amount>::from_si(pluss::make_series({1.0, 1.0, 1.0, 1.0}))).si_value();
  out.writeln("T (K) =", t.items<double>());
  out.writeln("T / p (K/Pa) =", t.div(p).items<double>());
}
