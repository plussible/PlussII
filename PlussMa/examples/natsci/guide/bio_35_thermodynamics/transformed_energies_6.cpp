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
  const auto ph = vec({7.0});
  const auto pka = vec({6.5});
  // a temperature given in degrees Celsius instead of kelvin: R T is a tenth of what it should be, and every energy in the group term is wrong
  const auto right = thermo::transformed_formation_gibbs(vec({-500000.0}), 1.0, pka, ph, 298.15);
  const auto wrong = thermo::transformed_formation_gibbs(vec({-500000.0}), 1.0, pka, ph, 25.0);
  out.writeln("at 298.15 K, kJ/mol ", flat(right.div(1000.0)));
  out.writeln("at 25 (Celsius given as kelvin), kJ/mol ", flat(wrong.div(1000.0)));
  // the number of protons enters twice: as n in the Legendre term and as the number of pKa values; they must be consistent
  const auto one_pka = thermo::transformed_formation_gibbs(vec({-500000.0}), 1.0, vec({6.5}), ph, 298.15);
  const auto two_h = thermo::transformed_formation_gibbs(vec({-500000.0}), 2.0, vec({6.5}), ph, 298.15);
  out.writeln("n = 1, one pKa, kJ/mol ", flat(one_pka.div(1000.0)));
  out.writeln("n = 2, one pKa, kJ/mol ", flat(two_h.div(1000.0)));
  // a group with no microspecies
  try {
    thermo::transformed_group_gibbs({}, ph, 3.0, vec({0.1}), 298.15);
  } catch (const pluss::Error &e) {
    out.writeln("empty group: ", e.message());
  }
}
