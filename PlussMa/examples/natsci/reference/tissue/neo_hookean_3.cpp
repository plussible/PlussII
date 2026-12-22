#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto mu = pluss::make_series({10.0, 40.0, 160.0}).unsqueeze(-1);
  const auto lambda = pluss::make_series({1.1, 1.3, 1.6});
  const auto stress = tis::uniaxial_stress(tis::neo_hookean(mu), lambda);
  out.writeln("shape =", stress.sizes());
  for (int i = 0; i < 3; ++i)
    out.writeln("mu =", mu.select(0, i).items<double>(), " stress =", stress.select(0, i).items<double>());
}
