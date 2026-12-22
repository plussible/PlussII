#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lambda = pluss::make_series({1.1, 1.3, 1.6});
  out.writeln("stress =", tis::equibiaxial_stress(tis::neo_hookean(40.0), lambda).items<double>());
  out.writeln("closed =", lambda.square().sub(lambda.pow(-4.0)).mul(40.0).items<double>());
}
