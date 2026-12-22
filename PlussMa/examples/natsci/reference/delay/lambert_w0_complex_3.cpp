#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // path_steps is the number of points on the path from 0 to z; the final polish does the work, so even one step reaches full accuracy.
  const auto zr = pluss::make_series({-0.36});
  const auto zi = pluss::make_series({0.0});
  const auto z = pluss::series::complex(zr, zi);
  for (int steps : {1, 4, 64}) {
    const auto w = delay::lambert_w0_complex(zr, zi, steps, 5);
    const auto value = pluss::series::complex(w.re, w.im);
    out.writeln("path_steps =", steps, " residual =", value.mul(value.exp()).sub(z).abs().amax().item<double>());
  }
}
