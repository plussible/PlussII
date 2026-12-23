#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace kinetics = biology::systems::kinetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the Hill coefficient sets how switch-like the response is: activation and repression at ligand 0.25 ... 4 for K = 1
  const auto ligand = vec({0.25, 0.5, 1.0, 2.0, 4.0});
  out.writeln("ligand               ", flat(ligand));
  for (double n : {1.0, 2.0, 4.0}) {
    out.writeln("activation, n = ", n, "  ", flat(kinetics::hill_activation(ligand, 1.0, 1.0, n)));
    out.writeln("repression, n = ", n, "  ", flat(kinetics::hill_repression(ligand, 1.0, 1.0, n)));
  }
  // the Michaelis constant from the elementary rate constants: Km = (k_-1 + kcat) / k_1
  out.writeln("Km from k1 = 10, k-1 = 5, kcat = 5 = ", flat(kinetics::michaelis_constant(vec({5.0}), vec({5.0}), vec({10.0}))));
}
