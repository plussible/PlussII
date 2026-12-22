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
    thermo::iso_t(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
