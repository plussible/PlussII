#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace estimation = common::estimation;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// initial rates of an enzyme measured at six substrate concentrations (mM -> umol/min)
static pluss::Series substrate() { return vec({0.5, 1.0, 2.0, 4.0, 8.0, 16.0}); }
static pluss::Series rate() { return vec({0.3201, 0.4880, 0.8052, 1.1356, 1.4274, 1.6291}); }
// the model sees a batch of parameter vectors beta [lanes, 2] = (Vmax, Km) and returns the predicted rates [lanes, 6]
static pluss::Series michaelis_menten(const pluss::Series &beta) {
  const auto vmax = beta.select(-1, 0).unsqueeze(-1), km = beta.select(-1, 1).unsqueeze(-1);
  return vmax.mul(substrate()).div(km.add(substrate()));
}


int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto fit = estimation::levenberg_marquardt(michaelis_menten, rate(), mat({{1.0, 1.0}}));
  const double sse_min = flat(fit.sse)[0], sigma2 = sse_min / 4.0;
  const auto g = pluss::series::arange(0, 41, 1, pluss::ScalarType::Float64).mul(0.075).add(1.5);
  const auto profile = estimation::profile_likelihood(michaelis_menten, rate(), vec({1.9, 2.7}), 1, g);
  const auto pointwise = estimation::profile_interval(profile, sse_min, sigma2, 0.05, 1);
  const auto joint = estimation::profile_interval(profile, sse_min, sigma2, 0.05, 2);
  const auto wald = estimation::confidence_intervals(fit);
  out.writeln("threshold  chi2(0.95, 1) = ", estimation::chi2_quantile(0.95, 1), ",  chi2(0.95, 2) = ", estimation::chi2_quantile(0.95, 2));
  out.writeln("Km, profile interval (pointwise)   = [", pointwise.first, ", ", pointwise.second, "]");
  out.writeln("Km, profile interval (simultaneous) = [", joint.first, ", ", joint.second, "]");
  out.writeln("Km, Wald interval from the Jacobian = [", flat(wald.lower)[1], ", ", flat(wald.upper)[1], "]");
}
