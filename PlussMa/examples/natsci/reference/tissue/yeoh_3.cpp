#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.2, 1.6, 2.0, 2.4});
  const auto flat = tis::uniaxial_stress(tis::yeoh(20.0, 0.0, 0.0), lambda);
  const auto stiff = tis::uniaxial_stress(tis::yeoh(20.0, 0.0, 0.5), lambda);
  out.writeln("secant modulus, c30 = 0   =", flat.div(lambda.sub(1.0)).items<double>());
  out.writeln("secant modulus, c30 = 0.5 =", stiff.div(lambda.sub(1.0)).items<double>());
}
