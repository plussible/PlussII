#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto gamma = pluss::make_series({0.1, 0.4, 0.8, 1.2});
  const auto s = tis::simple_shear(tis::fung(10.0, 2.0), gamma);
  out.writeln("shear stress   =", s.shear_stress.items<double>());
  out.writeln("secant modulus =", s.shear_stress.div(gamma).items<double>());
}
