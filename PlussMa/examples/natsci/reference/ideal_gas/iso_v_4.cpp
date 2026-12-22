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
  try {
    thermo::iso_v(ScalarQuantity<common::Mass>::from_si(0.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.0), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(400.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
