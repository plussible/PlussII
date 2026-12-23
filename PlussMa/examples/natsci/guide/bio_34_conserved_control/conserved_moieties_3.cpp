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
// an adenylate-like pair of species: A (charged) and B (discharged), A + B = T always. Reaction 1 charges B -> A at rate k1 B, reactions 2 and 3
// discharge A -> B at rates k2 A and k3 A. Stoichiometry [species, reactions]
static pluss::Series stoich() { return mat({{1.0, -1.0, -1.0}, {-1.0, 1.0, 1.0}}); }
static auto rates(double k1, double k2, double k3) {
  return [=](const pluss::Series &x) {
    const auto a = x.select(-1, 0), b = x.select(-1, 1);
    return b.mul(k1).unsqueeze(-1).unite(std::vector<pluss::Series>{a.mul(k2).unsqueeze(-1), a.mul(k3).unsqueeze(-1)}, -1);
  };
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto n = stoich();
  const auto v = rates(3.0, 1.0, 1.0);
  const auto gamma = control::conservation_laws(n);
  const auto steady = control::steady_state(v, n, vec({5.0, 5.0}), gamma, vec({10.0 / std::sqrt(2.0)}));
  const auto x = steady.state, flux = v(x);
  const auto e = control::elasticities(v, x);
  // with the conservation law the coefficients need Gamma as the third argument; without it N E is singular
  const auto c = control::coefficients(n, e, gamma);
  const auto cj = control::scale_flux(c.flux, flux);
  const auto cs = control::scale_concentration(c.concentration, x, flux);
  out.writeln("scaled flux control of reaction 1 (rows: fluxes, columns: reactions) ", flat(cj.select(0, 0)));
  out.writeln("scaled concentration control of A (columns: reactions)            ", flat(cs.select(0, 0)));
  out.writeln("scaled elasticities (reactions x species) ", flat(control::scale_elasticities(e, x, flux)));
  // the summation theorem: scaled flux coefficients add to 1 and scaled concentration coefficients to 0
  out.writeln("summation defect  ", flat(control::summation_defect(cj, cs)));
  // the connectivity theorem on the free directions
  out.writeln("connectivity defect ", flat(control::connectivity_defect(c, e, control::free_directions(gamma))));
}
