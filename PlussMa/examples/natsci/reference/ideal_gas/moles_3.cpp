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
  const auto v = pluss::make_series({0.001, 0.002, 0.004});
  const auto n = thermo::moles(SeriesQuantity<common::Pressure>::from_si(pluss::make_series({101325.0, 101325.0, 101325.0})), SeriesQuantity<common::Volume>::from_si(v), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0}))).si_value();
  out.writeln("n (mol) =", n.items<double>(), " n / V =", n.div(v).items<double>());
}
