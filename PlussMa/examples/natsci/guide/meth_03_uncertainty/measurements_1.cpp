#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace units = common::units;
using pluss::Series;
static std::vector<double> flat(const Series &s) { return s.reshape({s.numel()}).items<double>(); }


int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  using Mass = common::ScalarQuantity<common::Mass>;
  using Length = common::ScalarQuantity<common::Length>;
  // a metal block: mass 0.4520 +- 0.0005 kg and three edges, each read once with its own standard uncertainty
  const common::Measurement<common::Mass> mass(Mass::from(0.4520, units::kilogram), Mass::from(0.0005, units::kilogram));
  const common::Measurement<common::Length> a(Length::from(0.0800, units::metre), Length::from(0.0002, units::metre));
  const common::Measurement<common::Length> b(Length::from(0.0500, units::metre), Length::from(0.0002, units::metre));
  const common::Measurement<common::Length> c(Length::from(0.0250, units::metre), Length::from(0.0002, units::metre));
  out.writeln("mass: ", mass.value().si_value(), " kg, relative uncertainty ", mass.relative_standard_uncertainty());
  out.writeln("edge a: ", a.value().si_value(), " m, interval [", a.lower().si_value(), ", ", a.upper().si_value(), "] m");
  const auto volume = a * b * c;
  out.writeln("volume  = ", volume.value().si_value() * 1.0e6, " +- ", volume.standard_uncertainty().si_value() * 1.0e6, " cm^3, relative ", volume.relative_standard_uncertainty());
  const auto density = mass / volume;
  out.writeln("density = ", density.value().si_value(), " +- ", density.standard_uncertainty().si_value(), " kg/m^3, relative ", density.relative_standard_uncertainty());
}
