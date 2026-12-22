#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto radius = pluss::make_series({4.0e-3, 2.0e-3, 1.0e-3, 0.5e-3});
  const auto r = hemo::poiseuille_resistance(3.5e-3, 0.1, radius);
  out.writeln("radius (mm)    =", radius.mul(1e3).items<double>());
  out.writeln("R / R(4 mm)    =", r.div(r.select(0, 0)).items<double>());
}
