#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // A -> B -> C: R1 is uphill alone (+5 kJ/mol), R2 is strongly downhill (-10 kJ/mol); every concentration between 1 uM and 10 mM
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::Pathway path{.stoichiometry = stoich, .dg0 = pluss::make_series({5.0, -10.0}), .c_min = {1e-6, 1e-6, 1e-6}, .c_max = {1e-2, 1e-2, 1e-2}};
  for (double t : {280.0, 298.15, 320.0}) {
    path.temperature = t;
    out.writeln("T =", t, " MDF =", pth::max_min_driving_force(path).mdf, " closed =", (5.0 + pth::gas_constant_kj() * t * std::log(1e4)) / 2.0);
  }
}
