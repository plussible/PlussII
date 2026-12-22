#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto omega = pluss::make_series({0.0, 0.5, 1.0, 2.0, 100.0});
  const auto z = hemo::windkessel2_impedance(omega, 1.0, 1.0);
  out.writeln("omega =", omega.items<double>());
  out.writeln("|Z|   =", z.abs().items<double>());
  out.writeln("phase =", z.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}
