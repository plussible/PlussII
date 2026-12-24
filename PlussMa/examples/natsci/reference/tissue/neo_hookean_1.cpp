#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lambda = pluss::make_series({1.0, 1.1, 1.25, 1.5, 2.0});
  const auto stress = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("stretch =", lambda);
  out.writeln("stress  =", stress);
  out.writeln("closed  =", lambda.square().sub(lambda.reciprocal()).mul(40.0));
}
