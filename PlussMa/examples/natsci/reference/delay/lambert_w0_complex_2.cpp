#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // Complex and negative arguments, including the branch point -1/e where W = -1. Each result is checked by substituting it into w e^w.
  const auto zr = pluss::make_series({0.0, -std::exp(-1.0), -0.2});
  const auto zi = pluss::make_series({1.0, 0.0, 0.0});
  const auto w = delay::lambert_w0_complex(zr, zi);
  const auto value = pluss::series::complex(w.re, w.im);
  const auto z = pluss::series::complex(zr, zi);
  out.writeln("Re W         =", w.re.items<double>());
  out.writeln("Im W         =", w.im.items<double>());
  out.writeln("|w e^w - z|  =", value.mul(value.exp()).sub(z).abs().items<double>());
}
