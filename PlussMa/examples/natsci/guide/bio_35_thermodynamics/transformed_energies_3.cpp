#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace thermo = biology::metabolism::thermodynamics;
namespace pathway = biology::metabolism::pathway_thermodynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double t = 298.15;
  // an isomerisation  A <-> B  of two acids with different pKa (energies illustrative): A has pKa 6.5 and B has pKa 8.0
  const auto ph = vec({5.0, 6.0, 7.0, 8.0, 9.0});
  const auto ga = thermo::transformed_formation_gibbs(vec({-500000.0}), 1.0, vec({6.5}), ph, t);
  const auto gb = thermo::transformed_formation_gibbs(vec({-498000.0}), 1.0, vec({8.0}), ph, t);
  const auto g = ga.unsqueeze(-1).unite(std::vector<pluss::Series>{gb.unsqueeze(-1)}, 1);   // [pH, 2]
  const auto dg = thermo::reaction_gibbs(g, vec({-1.0, 1.0}));                              // formation energy of B minus that of A
  out.writeln("pH                              ", flat(ph));
  out.writeln("transformed Delta_r G'o, kJ/mol ", flat(dg.div(1000.0)));
  out.writeln("apparent equilibrium constant   ", flat(thermo::apparent_equilibrium_constant(dg, t)));
  // away from equilibrium: with [B]/[A] = 0.01 the reaction energy Delta_r G' = Delta_r G'o + R T ln Q
  const auto ln_q = vec({std::log(0.01)}).select(0, 0);
  out.writeln("Delta_r G' at Q = 0.01, kJ/mol  ", flat(thermo::reaction_gibbs_at(dg, ln_q, t).div(1000.0)));
}
