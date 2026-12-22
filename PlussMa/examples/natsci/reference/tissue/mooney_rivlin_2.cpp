#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0});
  const auto a = tis::uniaxial_stress(tis::mooney_rivlin(20.0, 0.0), lambda);
  const auto b = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("largest difference =", a.sub(b).abs().amax().item<double>());
}
