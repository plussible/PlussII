#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto stoich = pluss::make_series({-1.0, 1.0, -1.0, 1.0}).reshape({4, 1});
  const double rt = pth::gas_constant_kj() * 298.15;
  const pth::Pathway path{.stoichiometry = stoich, .dg0 = pluss::make_series({20.0}), .c_min = {1e-6, 1e-6, 1e-3, 1e-3}, .c_max = {1e-2, 1e-2, 1e-2, 1e-2},
                          .ratios = {{.numerator = 2, .denominator = 3, .ratio = 10.0}}};
  const auto r = pth::max_min_driving_force(path);
  const auto c = pluss::make_series(r.ln_concentration).exp();
  out.writeln("MDF =", r.mdf, " closed =", -20.0 + rt * std::log(10.0) + rt * std::log(1e4));
  out.writeln("ATP / ADP =", c.items<double>()[2] / c.reshape({-1}).select(0, 3));
}
