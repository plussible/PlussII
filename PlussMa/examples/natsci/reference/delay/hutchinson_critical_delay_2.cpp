#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // At the critical delay the linearised equation x' = -r x(t - tau) has the purely imaginary root i r, so the oscillation has period 4 tau*.
  const double r = 1.5;
  const double tau = delay::hutchinson_critical_delay(r);
  const auto zero = pluss::make_series({0.0});
  const auto root = delay::rightmost_root(zero, pluss::make_series({r}), pluss::make_series({tau}));
  out.writeln("tau*             =", tau);
  out.writeln("|real part|      =", root.re.abs().items<double>());
  out.writeln("imaginary part   =", root.im.items<double>(), " (r =", r, ")");
  out.writeln("period           =", root.im.reciprocal().mul(2.0 * std::numbers::pi).items<double>(), " 4 tau* =", 4.0 * tau);
}
