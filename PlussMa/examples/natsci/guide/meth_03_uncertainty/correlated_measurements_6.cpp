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
  using Cov = common::DimensionPower<common::Dimensionless, 2>;
  // map() is the LINEAR map y = A x. For a nonlinear quantity g(x), use g(x) as the value and take only the covariance from map(A = gradient of g)
  const double vmax = 1.9125, km = 2.7497;
  const common::CorrelatedMeasurement<common::Dimensionless> estimate(common::SeriesQuantity<common::Dimensionless>::from_si(pluss::series::make({vmax, km})),
                                                                       common::SeriesQuantity<Cov>::from_si(pluss::series::make({{0.00062, 0.00224}, {0.00224, 0.01084}})));
  const auto product = estimate.map(pluss::series::make({{km, vmax}}));   // gradient of g = Vmax * Km
  out.writeln("g(x) = Vmax Km                  = ", vmax * km);
  out.writeln("value returned by map(gradient) = ", flat(product.values().si_value()), "   (that is A x = 2 g here, not g)");
  out.writeln("variance from map(gradient)     = ", flat(product.covariance().si_value()), "   (this part is what the delta method needs)");
}
