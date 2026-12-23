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
  // three starting points fitted in ONE call: each row of beta0 is a lane
  const auto fit = estimation::levenberg_marquardt(michaelis_menten, rate(), mat({{1.0, 1.0}, {10.0, 0.1}, {0.5, 20.0}}));
  out.writeln("beta (Vmax, Km per lane) = ", flat(fit.beta));
  out.writeln("sum of squares per lane  = ", flat(fit.sse));
  out.writeln("iterations per lane      = ", flat(fit.iterations));
  out.writeln("converged per lane       = ", flat(fit.converged));
  // two data sets against one start: y may be [lanes, observations]
  const auto second = vec({0.30, 0.50, 0.80, 1.15, 1.40, 1.65});
  const auto both = pluss::series::make(std::vector<double>{0.3201, 0.4880, 0.8052, 1.1356, 1.4274, 1.6291, 0.30, 0.50, 0.80, 1.15, 1.40, 1.65}, {2, 6}).to(pluss::ScalarType::Float64);
  const auto pair = estimation::levenberg_marquardt(michaelis_menten, both, mat({{1.0, 1.0}, {1.0, 1.0}}));
  out.writeln("two data sets, beta      = ", flat(pair.beta));
  (void)second;
}
