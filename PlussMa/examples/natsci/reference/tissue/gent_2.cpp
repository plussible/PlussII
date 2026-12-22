#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto lambda = pluss::make_series({1.2, 1.8, 2.5});
  const auto a = tis::uniaxial_stress(tis::gent(40.0, 1e6), lambda);
  const auto b = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("relative difference =", a.sub(b).abs().div(b).items<double>());
}
