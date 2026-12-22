#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto omega = pluss::make_series({7.5398, 7.5398, 7.5398});
  const auto r = pluss::make_series({0.8, 1.0, 1.4});
  const auto c = pluss::make_series({2.0, 1.5, 0.6});
  const auto z = hemo::windkessel2_impedance(omega, r, c);
  out.writeln("R    =", r.items<double>());
  out.writeln("C    =", c.items<double>());
  out.writeln("Re Z =", z.re.items<double>());
  out.writeln("Im Z =", z.im.items<double>());
  out.writeln("|Z|  =", z.abs().items<double>());
}
