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
  using Cov = common::DimensionPower<common::Length, 2>;
  // three stations at once: values [3, 2] and covariance [3, 2, 2]; the map is applied to every station
  const auto values = common::SeriesQuantity<common::Length>::from_si(pluss::series::make(std::vector<double>{1, 2, 3, 4, 5, 6}, {3, 2}));
  const auto cov = common::SeriesQuantity<Cov>::from_si(pluss::series::make(std::vector<double>{1, 0.5, 0.5, 4,   2, 0, 0, 3,   1, -0.5, -0.5, 1}, {3, 2, 2}));
  const common::CorrelatedMeasurement<common::Length> stations(values, cov, common::CovarianceCheck::PositiveDefinite);
  const auto mean = stations.map(pluss::series::make({{0.5, 0.5}}));
  out.writeln("station means          = ", flat(mean.values().si_value()), "  shape ", mean.values().si_value().sizes());
  out.writeln("variance of each mean  = ", flat(mean.covariance().si_value()), "  shape ", mean.covariance().si_value().sizes());
  out.writeln("check level kept       = ", mean.check() == common::CovarianceCheck::PositiveSemidefinite ? "positive semidefinite" : "other");
}
