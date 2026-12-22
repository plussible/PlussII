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
    thermo::delta_e(ScalarQuantity<common::Energy>::from_si(100.0), ScalarQuantity<common::Energy>::from_si(std::nan("")));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
