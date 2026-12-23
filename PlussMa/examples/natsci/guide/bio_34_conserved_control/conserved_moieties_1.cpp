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
  // the conservation laws are the left null space of N: combinations of species that never change
  const auto gamma = control::conservation_laws(n);
  out.writeln("number of conservation laws ", std::vector<double>{static_cast<double>(gamma.size(0))});
  out.writeln("Gamma (one row, normalised, sign arbitrary) ", flat(gamma.abs()));
  out.writeln("Gamma N (should be 0)       ", flat(gamma.matmul(n).abs()));
  // the free directions are the species changes that the conservation laws allow
  const auto free = control::free_directions(gamma);
  out.writeln("free directions (one column) ", flat(free.abs()));
  out.writeln("Gamma times free directions  ", flat(gamma.matmul(free).abs()));
  // a pathway with no conservation: S -> X1 -> X2 -> P has no moiety conserved, so Gamma has no rows
  const auto open = control::conservation_laws(mat({{1.0, -1.0, 0.0}, {0.0, 1.0, -1.0}}));
  out.writeln("laws of the open chain      ", std::vector<double>{static_cast<double>(open.size(0))});
}
