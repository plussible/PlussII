#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace control = biology::metabolism::control;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// a chain  S -> X1 -> X2 -> P  with reversible mass-action steps: v1 = k1 S - r1 X1, v2 = k2 X1 - r2 X2, v3 = k3 X2   (S = 1 is held fixed)
static auto chain(double k1, double r1, double k2, double r2, double k3) {
  return [=](const pluss::Series &x) {
    const auto x1 = x.select(-1, 0), x2 = x.select(-1, 1);
    const auto v1 = x1.mul(-r1).add(k1), v2 = x1.mul(k2).sub(x2.mul(r2)), v3 = x2.mul(k3);
    return v1.unsqueeze(-1).unite(std::vector<pluss::Series>{v2.unsqueeze(-1), v3.unsqueeze(-1)}, -1);
  };
}
// stoichiometry [species, reactions]
static pluss::Series stoich() { return mat({{1.0, -1.0, 0.0}, {0.0, 1.0, -1.0}}); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // check the theory against a direct experiment: raise the activity of step 1 (k1) by 1 percent and watch the steady flux
  const auto base = chain(2.0, 1.0, 3.0, 1.0, 1.0);
  const auto s0 = control::steady_state(base, stoich(), vec({1.0, 1.0}), pluss::series::undefined(), pluss::series::undefined());
  const auto c = control::coefficients(stoich(), control::elasticities(base, s0.state));
  const double j0 = flat(base(s0.state))[2];
  // scaled coefficient: relative change of the flux per relative change of the step (here v1 is proportional to k1 for fixed X1 only through the supply term)
  const auto scaled = control::scale_flux(c.flux, base(s0.state));
  out.writeln("scaled flux control coefficients of the flux J = ", flat(scaled.select(0, 2)));
  out.writeln("sum of them (the summation theorem says 1)      = ", flat(scaled.select(0, 2).sum()));
  // the response when all three catalytic constants are raised together by 1 percent: the flux rises by 1 percent
  const auto raised = chain(2.0 * 1.01, 1.0 * 1.01, 3.0 * 1.01, 1.0 * 1.01, 1.0 * 1.01);
  const auto s1 = control::steady_state(raised, stoich(), vec({1.0, 1.0}), pluss::series::undefined(), pluss::series::undefined());
  out.writeln("relative flux change for a 1% rise of every rate constant = ", flat(raised(s1.state))[2] / j0 - 1.0);
}
