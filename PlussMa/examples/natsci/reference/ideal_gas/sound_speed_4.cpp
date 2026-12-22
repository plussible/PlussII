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
    thermo::sound_speed(ScalarQuantity<common::Dimensionless>::from_si(1.0), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0), TemperaturePoint<>::from_si(300.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
