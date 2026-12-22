#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.001});
  const auto stress = tis::uniaxial_stress(tis::yeoh(20.0, -2.0, 0.3), lambda);
  out.writeln("stress / strain =", stress.div(lambda.sub(1.0)).items<double>(), " 6 c10 =", 6.0 * 20.0);
}
