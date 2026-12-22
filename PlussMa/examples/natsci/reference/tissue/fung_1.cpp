#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.05, 1.2, 1.4, 1.6});
  const auto stress = tis::uniaxial_stress(tis::fung(10.0, 2.0), lambda);
  out.writeln("stretch =", lambda.items<double>());
  out.writeln("stress  =", stress.items<double>());
  out.writeln("secant modulus =", stress.div(lambda.sub(1.0)).items<double>());
}
