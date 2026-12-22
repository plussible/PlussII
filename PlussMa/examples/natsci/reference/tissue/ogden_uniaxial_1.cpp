#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0});
  const auto ogden = tis::ogden_uniaxial(lambda, pluss::make_series({40.0}), pluss::make_series({2.0}));
  const auto neo = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("largest difference =", ogden.sub(neo).abs().amax().item<double>());
}
