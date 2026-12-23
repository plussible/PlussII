#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace estimation = common::estimation;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }

// initial rates of an enzyme measured at six substrate concentrations (mM -> umol/min)
static pluss::Series substrate() { return vec({0.5, 1.0, 2.0, 4.0, 8.0, 16.0}); }
static pluss::Series rate() { return vec({0.3201, 0.4880, 0.8052, 1.1356, 1.4274, 1.6291}); }
// the model sees a batch of parameter vectors beta [lanes, 2] = (Vmax, Km) and returns the predicted rates [lanes, 6]
static pluss::Series michaelis_menten(const pluss::Series &beta) {
  const auto vmax = beta.select(-1, 0).unsqueeze(-1), km = beta.select(-1, 1).unsqueeze(-1);
  return vmax.mul(substrate()).div(km.add(substrate()));
}
using Number = common::Dimensionless;   // Vmax and Km are carried as plain numbers, in the units they were fitted in
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  const auto fit = estimation::levenberg_marquardt(michaelis_menten, rate(), mat({{1.0, 1.0}}));
  // the covariance of the estimates: sigma^2 (J^T J)^{-1}, with sigma^2 = SSE / (n - p)
  const auto jtj = fit.jacobian.select(0, 0).transpose(0, 1).matmul(fit.jacobian.select(0, 0));
  const auto cov = jtj.linearalg.inverse().mul(fit.sse.reshape({-1}).select(0, 0).item<double>() / 4.0);
  out.writeln("estimates (Vmax, Km)      = ", fit.beta);
  out.writeln("covariance                = ", cov);
  const auto c = cov.reshape({-1});
  out.writeln("correlation of the estimates = ", c.select(0, 1).div(c.select(0, 0).mul(c.select(0, 3)).sqrt()));
  const common::CorrelatedMeasurement<Number> estimate(common::SeriesQuantity<Number>::from_si(fit.beta.select(0, 0)), common::SeriesQuantity<Number>::from_si(cov));
  // the initial slope Vmax / Km: its gradient (1/Km, -Vmax/Km^2) is a 1 x 2 matrix, and map() applies  C_y = A C A^T
  const auto vmax = fit.beta.reshape({-1}).select(0, 0), km = fit.beta.reshape({-1}).select(0, 1);
  const auto gradient = km.reciprocal().unsqueeze(0).unite(std::vector<pluss::Series>{vmax.neg().div(km.square()).unsqueeze(0)}, 0).reshape({1, 2});
  const auto slope = estimate.map(gradient);
  out.writeln("initial slope Vmax / Km       = ", vmax.div(km));
  out.writeln("its standard uncertainty     = ", slope.covariance().si_value().reshape({-1}).select(0, 0).sqrt());
  // ignoring the correlation: only the diagonal of the covariance
  const auto naive = cov.mul(pluss::series::eye(2, pluss::Config{}.with_dtype(pluss::ScalarType::Float64)));
  const common::CorrelatedMeasurement<Number> independent(common::SeriesQuantity<Number>::from_si(fit.beta.select(0, 0)), common::SeriesQuantity<Number>::from_si(naive));
  out.writeln("treating them as independent = ", independent.map(gradient).covariance().si_value().reshape({-1}).select(0, 0).sqrt());
}
