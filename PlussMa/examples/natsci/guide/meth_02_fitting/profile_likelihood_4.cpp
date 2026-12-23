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
  std::vector<double> fine;
  for (int i = 0; i <= 40; ++i)
    fine.push_back(1.5 + 0.075 * i);
  const auto interval = [&](const pluss::Series &grid) {
    return estimation::profile_interval(estimation::profile_likelihood(michaelis_menten, rate(), vec({1.9, 2.7}), 1, grid), sse_min, sigma2, 0.05, 1);
  };
  const auto a = interval(vec(fine));
  const auto b = interval(vec({1.5, 2.0, 2.5, 2.7, 3.0, 3.5, 4.0}));   // seven points: the crossing is interpolated across wide gaps
  const auto c = interval(vec({2.7, 2.8, 2.9, 3.0, 3.1, 3.2, 3.3, 3.5}));   // never goes below the estimate on the left
  out.writeln("41 grid points, step 0.075:  [", a.first, ", ", a.second, "]");
  out.writeln("7 grid points, steps 0.5:    [", b.first, ", ", b.second, "]");
  out.writeln("grid from 2.7 to 3.5:        [", c.first, ", ", c.second, "]");
}
