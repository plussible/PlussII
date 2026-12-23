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
  const auto values = common::SeriesQuantity<common::Length>::from_si(pluss::series::make({10.0, 20.0}));
  // the diagonal holds VARIANCES. A standard uncertainty of 0.3 m is 0.09 m^2 on the diagonal, not 0.3
  const auto row = pluss::series::make({{0.5, 0.5}});
  const common::CorrelatedMeasurement<common::Length> right(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{0.09, 0.0}, {0.0, 0.09}})));
  const common::CorrelatedMeasurement<common::Length> wrong(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{0.3, 0.0}, {0.0, 0.3}})));
  out.writeln("mean of the pair, standard uncertainty with 0.09 on the diagonal: ", std::sqrt((right.map(row).covariance().si_value()).reshape({-1}).select(0, 0).item<double>()), " m");
  out.writeln("with 0.3 on the diagonal (std. dev. typed as variance):          ", std::sqrt((wrong.map(row).covariance().si_value()).reshape({-1}).select(0, 0).item<double>()), " m");
}
