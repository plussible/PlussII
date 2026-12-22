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
    thermo::cp(ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0), ScalarQuantity<common::Dimensionless>::from_si(0.9));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
