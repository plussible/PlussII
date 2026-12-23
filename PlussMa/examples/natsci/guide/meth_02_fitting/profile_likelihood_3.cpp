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


// only the three lowest substrate concentrations: the curve has not bent over yet, so Vmax and Km trade off against each other
static pluss::Series low_model(const pluss::Series &beta) {
  const auto s = vec({0.5, 1.0, 2.0});
  return beta.select(-1, 0).unsqueeze(-1).mul(s).div(beta.select(-1, 1).unsqueeze(-1).add(s));
}
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto y = vec({0.3201, 0.4880, 0.8052});
  const auto fit = estimation::levenberg_marquardt(low_model, y, mat({{1.0, 1.0}}));
  out.writeln("fit on the low end: (Vmax, Km) = ", flat(fit.beta), ", sum of squares = ", flat(fit.sse));
  const double sse_min = flat(fit.sse)[0], sigma2 = 0.05 * 0.05;   // the instrument's stated standard deviation, 0.05
  const auto g = pluss::series::arange(0, 61, 1, pluss::ScalarType::Float64).mul(0.5).add(1.0);
  const auto profile = estimation::profile_likelihood(low_model, y, vec({2.0, 3.0}), 0, g);
  const auto interval = estimation::profile_interval(profile, sse_min, sigma2, 0.05, 1);
  out.writeln("Vmax grid 1 .. 31, profile interval = [", interval.first, ", ", interval.second, "]");
  const auto full = estimation::levenberg_marquardt(michaelis_menten, vec({0.3201, 0.4880, 0.8052, 1.1356, 1.4274, 1.6291}), mat({{1.0, 1.0}}));
  const auto wald = estimation::confidence_intervals(full);
  out.writeln("for comparison, the Wald interval for Vmax from all six readings = [", flat(wald.lower)[0], ", ", flat(wald.upper)[0], "]");
  out.writeln("excess chi2 at Vmax = 10, 20, 31    = ", flat(profile.sse.sub(sse_min).div(sigma2).select(0, 18)), " ", flat(profile.sse.sub(sse_min).div(sigma2).select(0, 38)), " ", flat(profile.sse.sub(sse_min).div(sigma2).select(0, 60)));
}
