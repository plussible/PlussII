#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace sensitivity = common::sensitivity;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// logistic growth  y' = r y (1 - y / K)  with p = (r, K): read each parameter as p.select(-1, i).unsqueeze(-1) so it broadcasts against y
static pluss::Series logistic(const pluss::Series &y, const pluss::Series &p) {
  const auto r = p.select(-1, 0).unsqueeze(-1), k = p.select(-1, 1).unsqueeze(-1);
  return r.mul(y).mul(y.div(k).neg().add(1.0));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto p = vec({0.8, 10.0});
  const auto s = sensitivity::trajectory(logistic, vec({1.0}), p, 0.0, 8.0, 8);
  // the state and sensitivities at each sample, then d ln y / d ln p: the percent change of y per percent change of the parameter
  for (std::int64_t k = 1; k <= 8; k += 1) {
    const auto yk = s.states.select(0, k), sk = s.dydp.select(0, k);
    const auto rel = sensitivity::normalized(sk, yk, p);
    out.writeln("t = ", k, "   y = ", flat(yk), "   d ln y/d ln r, d ln y/d ln K = ", flat(rel));
  }
}
