#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({0.7, 0.9, 1.1, 1.4});
  out.writeln("stretch =", lambda.items<double>());
  out.writeln("neo-Hookean   =", tis::uniaxial_stress(tis::neo_hookean(40.0), lambda).items<double>());
  out.writeln("Mooney-Rivlin =", tis::uniaxial_stress(tis::mooney_rivlin(15.0, 5.0), lambda).items<double>());
  out.writeln("Yeoh          =", tis::uniaxial_stress(tis::yeoh(20.0, 0.0, 0.5), lambda).items<double>());
  out.writeln("Fung          =", tis::uniaxial_stress(tis::fung(20.0, 2.0), lambda).items<double>());
}
