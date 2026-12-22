#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto gamma = pluss::make_series({-0.5, 0.0, 0.25, 0.5, 1.0});
  const auto s = tis::simple_shear(tis::neo_hookean(40.0), gamma);
  out.writeln("gamma  =", gamma.items<double>());
  out.writeln("shear  =", s.shear_stress.items<double>());
  out.writeln("normal =", s.normal_difference.items<double>());
}
