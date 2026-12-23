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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the formulas assume INDEPENDENT errors. Subtracting a measurement from itself has exactly zero error, but the formula adds the variances
  const common::Measurement<common::Length> x(common::ScalarQuantity<common::Length>::from(5.0, units::metre), common::ScalarQuantity<common::Length>::from(0.2, units::metre));
  const auto zero = x - x;
  out.writeln("x - x  = ", zero.value().si_value(), " +- ", zero.standard_uncertainty().si_value(), " m   (the true value is exactly 0 +- 0)");
  const auto square = x * x;
  out.writeln("x * x  = ", square.value().si_value(), " +- ", square.standard_uncertainty().si_value(), " m^2   (the correct x^2 has 2 x u = ", 2.0 * 5.0 * 0.2, ")");
}
