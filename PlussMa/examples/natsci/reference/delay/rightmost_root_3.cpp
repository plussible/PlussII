#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Sweep the delay for x' = -x(t - tau): stable until tau = pi/2, where the real part crosses zero.
  const auto tau = pluss::make_series({0.5, 1.0, 1.5, std::numbers::pi / 2.0, 1.8, 2.5});
  const auto zeros = tau.mul(0.0);
  const auto root = delay::rightmost_root(zeros, zeros.add(1.0), tau);
  out.writeln("tau =", tau.items<double>());
  out.writeln("Im  =", root.im.items<double>());
  out.print_defaults(PrintOptions{}.sci(3));
  out.writeln("Re  =", root.re.items<double>());
}
