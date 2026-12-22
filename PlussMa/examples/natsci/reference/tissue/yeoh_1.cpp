#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0, 2.5});
  const auto stress = tis::uniaxial_stress(tis::yeoh(20.0, -2.0, 0.3), lambda);
  const auto x = lambda.square().add(lambda.reciprocal().mul(2.0)).sub(3.0);
  const auto slope = x.mul(-4.0).add(20.0).add(x.square().mul(0.9));
  out.writeln("stress =", stress.items<double>());
  out.writeln("closed =", lambda.square().sub(lambda.reciprocal()).mul(2.0).mul(slope).items<double>());
}
