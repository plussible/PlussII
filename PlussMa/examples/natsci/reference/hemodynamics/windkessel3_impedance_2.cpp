#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto omega = pluss::make_series({0.0, 0.5, 1.0, 2.0, 5.0, 20.0});
  const auto z = hemo::windkessel3_impedance(omega, 0.1, 1.0, 1.0);
  out.writeln("omega =", omega.items<double>());
  out.writeln("Re Z  =", z.re.items<double>());
  out.writeln("Im Z  =", z.im.items<double>());
}
