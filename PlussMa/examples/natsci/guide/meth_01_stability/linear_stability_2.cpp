#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace stability = common::stability;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// the Brusselator  u' = A - (B + 1) u + u^2 v,  v' = B u - u^2 v  with A = 1; its steady state is (A, B / A)
static auto brusselator(double b) {
  return [=](const pluss::Series &x) {
    const auto u = x.select(-1, 0), v = x.select(-1, 1);
    const auto du = u.mul(-(b + 1.0)).add(1.0).add(u.square().mul(v));
    const auto dv = u.mul(b).sub(u.square().mul(v));
    return du.unsqueeze(-1).unite(std::vector<pluss::Series>{dv.unsqueeze(-1)}, -1);
  };
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // sweep the parameter B: at each value, evaluate the stability of the steady state (1, B)
  for (const double b : {0.5, 1.5, 1.9, 2.1, 3.0, 5.0}) {
    const auto r = stability::local_stability(brusselator(b), vec({1.0, b}));
    out.writeln("B = ", b, "   unstable eigenvalues = ", flat(r.unstable), "   marginal = ", flat(r.marginal));
  }
}
