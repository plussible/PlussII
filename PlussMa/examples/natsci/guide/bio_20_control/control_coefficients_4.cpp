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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // elasticities have one column per species and one row per reaction; coefficients() needs a stoichiometry that matches
  const auto v = chain(2.0, 1.0, 3.0, 1.0, 1.0);
  const auto s = control::steady_state(v, stoich(), vec({1.0, 1.0}), pluss::series::undefined(), pluss::series::undefined());
  const auto e = control::elasticities(v, s.state);
  try { (void)control::coefficients(stoich().select(1, 0).unsqueeze(1), e); } catch (const pluss::Error &err) { out.writeln("stoichiometry with one reaction: ", err.message()); }
  // coefficients of a single run are not a recipe for another: they hold only near the steady state they were computed at
  const auto v2 = chain(2.0, 1.0, 0.3, 1.0, 1.0);
  const auto c = control::coefficients(stoich(), e);
  out.writeln("control of J by step 2 computed at k2 = 3, used at k2 = 0.3: ", flat(c.flux.select(0, 2))[1]);
  const auto s2 = control::steady_state(v2, stoich(), vec({1.0, 1.0}), pluss::series::undefined(), pluss::series::undefined());
  out.writeln("control of J by step 2 recomputed at k2 = 0.3:               ", flat(control::coefficients(stoich(), control::elasticities(v2, s2.state)).flux.select(0, 2))[1]);
}
