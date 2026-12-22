#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // lambda + a + b e^{-lambda tau} = 0 with a = 0, b = pi/2, tau = 1: the root is exactly i pi/2, so the equilibrium sits on the stability boundary.
  const auto root = delay::rightmost_root(pluss::make_series({0.0}), pluss::make_series({std::numbers::pi / 2.0}), pluss::make_series({1.0}));
  out.writeln("|real part|    =", root.re.abs().items<double>());
  out.writeln("imaginary part =", root.im.items<double>(), " pi/2 =", std::numbers::pi / 2.0);
}
