#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4));
  const auto radius = pluss::make_series({1.0e-3, 1.0e-3, 1.0e-3});
  const auto mu = pluss::make_series({1.0e-3, 3.5e-3, 1.0e-2});
  const auto length = pluss::make_series({0.1, 0.1, 0.2});
  out.writeln("mu     =", mu.items<double>());
  out.writeln("L      =", length.items<double>());
  out.writeln("R      =", hemo::poiseuille_resistance(mu, length, radius).items<double>());
}
