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
  const auto v = chain(2.0, 1.0, 3.0, 1.0, 1.0);
  const auto steady = control::steady_state(v, stoich(), vec({1.0, 1.0}), pluss::series::undefined(), pluss::series::undefined());
  out.writeln("steady state (X1, X2)         = ", flat(steady.state), ", converged = ", steady.converged ? "yes" : "no");
  const auto fluxes = v(steady.state);
  out.writeln("steady fluxes (v1, v2, v3)    = ", flat(fluxes));
  // elasticities: how each rate changes with each species (rows: reactions, columns: X1, X2)
  const auto e = control::elasticities(v, steady.state);
  out.writeln("elasticities (3 x 2)          = ", flat(e));
  // control coefficients: how the steady flux and the steady concentrations respond to a change in each step's rate
  const auto c = control::coefficients(stoich(), e);
  out.writeln("flux control C^J (row = flux, column = step) = ", flat(c.flux));
  out.writeln("concentration control C^S (row = X1, X2)     = ", flat(c.concentration));
}
