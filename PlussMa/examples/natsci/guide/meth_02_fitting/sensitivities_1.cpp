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
  // y(0) = 1, r = 0.8, K = 10, observed at t = 0, 1, 2, 3
  const auto s = sensitivity::trajectory(logistic, vec({1.0}), vec({0.8, 10.0}), 0.0, 3.0, 3);
  out.writeln("times        ", flat(s.times));
  out.writeln("y(t)         ", flat(s.states));
  out.writeln("dy/dr  (t)   ", flat(s.dydp.select(-1, 0)));
  out.writeln("dy/dK  (t)   ", flat(s.dydp.select(-1, 1)));
  // the closed form at t = 3: with E = exp(r t), D = K + y0 (E - 1)   dy/dr = K y0 t E (K - y0) / D^2,  dy/dK = y0^2 E (E - 1) / D^2
  const double r = 0.8, k = 10.0, t = 3.0, e = std::exp(r * t), d = k + (e - 1.0);
  out.writeln("closed form at t = 3: dy/dr = ", k * t * e * (k - 1.0) / (d * d), ", dy/dK = ", e * (e - 1.0) / (d * d));
}
