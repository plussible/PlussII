#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto omega = pluss::make_series({3.0, 3.0, 3.0});
  const auto zc = pluss::make_series({0.0, 0.1, 0.3});
  const auto z = hemo::windkessel3_impedance(omega, zc, 1.0, 0.5);
  out.writeln("Zc   =", zc.items<double>());
  out.writeln("Re Z =", z.re.items<double>());
  out.writeln("Im Z =", z.im.items<double>());
}
