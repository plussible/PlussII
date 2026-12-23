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
  const auto v = rates(3.0, 1.0, 1.0);          // charge k1 = 3, discharge k2 = 1 and k3 = 1
  const auto gamma = control::conservation_laws(n);
  // the steady state with the total A + B = 10 as the conservation constraint
  const auto steady = control::steady_state(v, n, vec({5.0, 5.0}), gamma, vec({10.0 / std::sqrt(2.0)}));
  out.writeln("steady state (A, B) ", flat(steady.state), "  converged ", steady.converged ? "yes" : "no");
  out.writeln("sum A + B           ", std::vector<double>{flat(steady.state)[0] + flat(steady.state)[1]});
  out.writeln("fluxes (v1, v2, v3) ", flat(v(steady.state)));
}
