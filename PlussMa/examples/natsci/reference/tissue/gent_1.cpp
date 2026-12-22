#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.5, 2.5, 3.5, 4.0});
  out.writeln("stretch =", lambda.items<double>());
  out.writeln("Gent    =", tis::uniaxial_stress(tis::gent(40.0, 20.0), lambda).items<double>());
  out.writeln("neo-Hookean =", tis::uniaxial_stress(tis::neo_hookean(40.0), lambda).items<double>());
}
