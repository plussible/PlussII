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
  // an acid with one dissociable proton and pKa = 6.5: the binding polynomial P = 1 + 10^(pH - pKa) counts the species at a given pH
  const auto ph = vec({4.5, 5.5, 6.5, 7.5, 8.5});
  out.writeln("pH          ", flat(ph));
  out.writeln("P (pKa 6.5) ", flat(thermo::proton_binding_polynomial(ph, vec({6.5}))));
  // a diprotic acid (pKa 2.2 and 7.2, like phosphate's second and third steps shifted): P = 1 + 10^(pH - 2.2) + 10^(2 pH - 9.4)
  out.writeln("P (pKa 2.2, 7.2) ", flat(thermo::proton_binding_polynomial(ph, vec({2.2, 7.2}))));
  // the fraction of the fully protonated form is 1 / P
  out.writeln("fraction protonated, pKa 6.5 ", flat(thermo::proton_binding_polynomial(ph, vec({6.5})).reciprocal()));
}
