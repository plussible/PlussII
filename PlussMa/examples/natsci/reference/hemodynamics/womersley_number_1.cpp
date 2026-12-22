#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double omega = 2.0 * std::numbers::pi * 72.0 / 60.0;
  const auto alpha = hemo::womersley_number(pluss::make_series({12.5e-3}), pluss::make_series({omega}), 1060.0, 3.5e-3);
  out.writeln("omega =", omega, "rad/s  alpha =", alpha.items<double>());
}
