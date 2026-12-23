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
  // B = 3 has the steady state (1, 3). Asking about another point answers a different question: the count is the Jacobian's there
  const auto f = brusselator(3.0);
  const auto at_steady = stability::local_stability(f, vec({1.0, 3.0}));
  const auto elsewhere = stability::local_stability(f, vec({0.2, 0.2}));
  out.writeln("at the steady state (1, 3):   unstable = ", flat(at_steady.unstable), "   rate there = ", flat(f(vec({1.0, 3.0}))));
  out.writeln("at (0.2, 0.2):                unstable = ", flat(elsewhere.unstable), "   rate there = ", flat(f(vec({0.2, 0.2}))));
}
