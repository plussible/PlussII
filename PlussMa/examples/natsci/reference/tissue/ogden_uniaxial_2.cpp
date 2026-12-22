#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto mu = pluss::make_series({1.5, 0.004, -0.02}), alpha = pluss::make_series({1.3, 5.0, -2.0});
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0, 3.0, 5.0});
  const double mu0 = 0.5 * mu.mul(alpha).sum().item<double>();
  out.writeln("initial shear modulus =", mu0);
  out.writeln("Ogden       =", tis::ogden_uniaxial(lambda, mu, alpha).items<double>());
  out.writeln("neo-Hookean =", tis::uniaxial_stress(tis::neo_hookean(mu0), lambda).items<double>());
}
