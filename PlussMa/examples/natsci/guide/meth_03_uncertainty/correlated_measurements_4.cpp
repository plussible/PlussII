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
  using Cov = common::DimensionPower<common::Length, 2>;
  const auto values = common::SeriesQuantity<common::Length>::from_si(pluss::series::make({1.0, 2.0}));
  // a correlation above 1 is not a covariance: standard deviations 1 and 2 allow at most 2 off the diagonal
  try {
    const common::CorrelatedMeasurement<common::Length> bad(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0, 3.0}, {3.0, 4.0}})));
  } catch (const pluss::Error &e) {
    out.writeln("correlation 1.5:  ", e.message());
  }
  try {
    const common::CorrelatedMeasurement<common::Length> bad(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0, 2.0}, {0.0, 4.0}})));
  } catch (const pluss::Error &e) {
    out.writeln("asymmetric:       ", e.message());
  }
  try {
    const common::CorrelatedMeasurement<common::Length> bad(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0, 2.0}, {2.0, 4.0}})), common::CovarianceCheck::PositiveDefinite);
  } catch (const pluss::Error &e) {
    out.writeln("singular, strict: ", e.message());
  }
  const common::CorrelatedMeasurement<common::Length> fine(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0, 2.0}, {2.0, 4.0}})));
  out.writeln("singular, default check accepts the perfectly correlated pair.");
}
