#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace units = common::units;
using pluss::Series;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  using Cov = common::DimensionPower<common::Length, 2>;
  // two lengths read off the same ruler share an error: covariance [[1, 0.5], [0.5, 4]] mm^2 written in m^2
  const common::CorrelatedMeasurement<common::Length> pair(common::SeriesQuantity<common::Length>::from_si(pluss::series::make({0.020, 0.050})), common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0e-6, 0.5e-6}, {0.5e-6, 4.0e-6}})));
  const auto sum = pair.map(pluss::series::make({{1.0, 1.0}}));
  const auto diff = pair.map(pluss::series::make({{1.0, -1.0}}));
  out.writeln("a + b = ", sum.values().si_value(), " m, variance ", sum.covariance().si_value().mul(1.0e6), " mm^2  (independent: 5)");
  out.writeln("a - b = ", diff.values().si_value(), " m, variance ", diff.covariance().si_value().mul(1.0e6), " mm^2  (independent: 5)");
  // a whole matrix at once: both combinations, and the full 2 x 2 covariance of the pair of results
  const auto both = pair.map(pluss::series::make({{1.0, 1.0}, {1.0, -1.0}}));
  out.writeln("(sum, difference) covariance = ", both.covariance().si_value().mul(1.0e6), " mm^2");
}
