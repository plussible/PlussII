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
  const common::CorrelatedMeasurement<common::Length> ok(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  try {
    (void)ok.map(pluss::series::make({{1.0, 1.0, 1.0}}));
  } catch (const pluss::Error &e) {
    out.writeln("matrix with three columns: ", e.message());
  }
  try {
    const common::CorrelatedMeasurement<common::Length> bad(common::SeriesQuantity<common::Length>::from_si(pluss::series::make({1.0, std::nan("")})), common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  } catch (const pluss::Error &e) {
    out.writeln("NaN value:                 ", e.message());
  }
  try {
    const common::CorrelatedMeasurement<common::Length> bad(values, common::SeriesQuantity<Cov>::from_si(pluss::series::make({{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}})));
  } catch (const pluss::Error &e) {
    out.writeln("3 x 3 covariance, 2 values: ", e.message());
  }
}
