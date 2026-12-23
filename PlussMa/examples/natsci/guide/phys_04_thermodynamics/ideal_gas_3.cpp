#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>


using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace thermo = pluss::ma::natsci::physics::thermo;

int main() {
  OutputEngine out;
  const auto amount = common::ScalarQuantity<common::Amount>::from_si(1.0);
  const auto temperature = common::TemperaturePoint<>::from_si(300.0);
  const auto volume = common::ScalarQuantity<common::Volume>::from_si(0.0249);

  // a volume that is not positive
  try {
    (void)thermo::pressure(amount, temperature, common::ScalarQuantity<common::Volume>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln("zero volume:        ", e.message());
  }
  // a temperature at or below absolute zero
  try {
    (void)thermo::pressure(amount, common::TemperaturePoint<>::from_si(-5.0), volume);
  } catch (const pluss::Error &e) {
    out.writeln("negative kelvin:    ", e.message());
  }
  // a heat ratio that is not above one
  try {
    const auto r = common::ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0);
    (void)thermo::cv(r, common::ScalarQuantity<common::Dimensionless>::from_si(1.0));
  } catch (const pluss::Error &e) {
    out.writeln("heat ratio of one:  ", e.message());
  }
}
