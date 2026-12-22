#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto b = pluss::make_series({0.5, 2.0, 4.0}).unsqueeze(-1);
  const auto lambda = pluss::make_series({1.1, 1.3, 1.5});
  const auto stress = tis::uniaxial_stress(tis::fung(10.0, b), lambda);
  for (int i = 0; i < 3; ++i)
    out.writeln("b =", b.select(0, i).items<double>(), " stress =", stress.select(0, i).items<double>());
}
