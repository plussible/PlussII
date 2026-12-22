#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(6));
  const auto r = hemo::poiseuille_resistance(3.5e-3, 0.1, pluss::make_series({1.0e-3}));
  out.writeln("R =", r.items<double>(), "Pa s / m^3");
}
