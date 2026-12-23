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
  const double rt_kj = 8.314462618e-3 * 298.15;   // R T in kJ/mol at 298.15 K
  out.writeln("RT at 298.15 K, kJ/mol ", std::vector<double>{rt_kj});
  // a monoprotic acid HA with formation energy -500 kJ/mol (an illustrative number), pKa 6.5, one hydrogen in the protonated form
  const auto ph = vec({5.0, 6.0, 6.5, 7.0, 8.0, 9.0});
  const auto group = thermo::transformed_formation_gibbs(vec({-500000.0}), 1.0, vec({6.5}), ph, 298.15);
  out.writeln("pH                                    ", flat(ph));
  out.writeln("transformed formation energy, kJ/mol  ", flat(group.div(1000.0)));
  // a species that cannot lose its proton in this range has only the Legendre term N_H R T ln10 pH: a straight line in pH
  const auto fixed = thermo::transformed_formation_gibbs_fixed(vec({-500000.0}), 1.0, ph, 298.15);
  out.writeln("same, fixed protonation, kJ/mol       ", flat(fixed.div(1000.0)));
  out.writeln("difference group - fixed, kJ/mol      ", flat(group.sub(fixed).div(1000.0)));
  out.writeln("-RT ln P, kJ/mol (the same thing)     ", flat(thermo::proton_binding_polynomial(ph, vec({6.5})).log().mul(-rt_kj)));
}
