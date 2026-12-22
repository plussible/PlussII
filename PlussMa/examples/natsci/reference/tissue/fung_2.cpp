#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto lambda = pluss::make_series({1.1, 1.3, 1.5});
  const auto x = lambda.square().add(lambda.reciprocal().mul(2.0)).sub(3.0);
  out.writeln("stress =", tis::uniaxial_stress(tis::fung(10.0, 2.0), lambda).items<double>());
  out.writeln("closed =", lambda.square().sub(lambda.reciprocal()).mul(20.0).mul(x.mul(2.0).exp()).items<double>());
}
