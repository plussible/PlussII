#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double r = 1.2, c = 0.8;
  const auto z = hemo::windkessel2_impedance(pluss::make_series({1.0 / (r * c)}), r, c);
  out.writeln("|Z|   =", z.abs().items<double>(), " R / sqrt(2) =", r / std::sqrt(2.0));
  out.writeln("phase =", z.arg().items<double>(), " -pi/4 =", -std::numbers::pi / 4.0);
}
