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
  // extended Debye-Hueckel: ln gamma = -alpha z^2 sqrt(I) / (1 + B sqrt(I)), here with alpha = 1.17582 and B = 1.6
  const auto charge = vec({1.0, 2.0, 3.0});
  const auto ionic = vec({0.1});
  out.writeln("ln gamma for charges 1, 2, 3 at I = 0.1 M ", flat(thermo::debye_huckel_ln_gamma(charge, ionic, 1.17582)));
  // ionic strength dependence of the correction term DH(I, T), in J/mol, at 298.15 K
  const auto strengths = vec({0.0, 0.05, 0.1, 0.25, 0.5});
  out.writeln("ionic strength, M     ", flat(strengths));
  out.writeln("DH(I, 298.15 K), J/mol ", flat(thermo::debye_huckel_factor(strengths, 298.15)));
  // temperature dependence at I = 0.1 M
  for (double t : {278.15, 298.15, 318.15})
    out.writeln("T = ", std::vector<double>{t}, " K   DH(0.1 M) ", flat(thermo::debye_huckel_factor(vec({0.1}), t)));
  // the formation energy of Mg2+ at three temperatures, kJ/mol
  out.writeln("Delta_f G(Mg2+), kJ/mol at 278.15, 298.15, 318.15 K ", std::vector<double>{thermo::magnesium_formation_gibbs(278.15) / 1000.0, thermo::magnesium_formation_gibbs(298.15) / 1000.0, thermo::magnesium_formation_gibbs(318.15) / 1000.0});
}
