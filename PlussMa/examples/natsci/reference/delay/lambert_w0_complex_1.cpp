#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // W(z) solves w e^w = z. For real z >= 0 it is real: W(1) is the omega constant 0.5671432904, and W(e) = 1.
  const auto z = pluss::make_series({0.0, 1.0, std::numbers::e});
  const auto w = delay::lambert_w0_complex(z, z.mul(0.0));
  out.writeln("z    =", z.items<double>());
  out.writeln("W    =", w.re.items<double>());
  out.writeln("Im W =", w.im.abs().items<double>());
}
