#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(10);
  // The two optional knobs: path_steps walks from 0 to z in that many Newton continuation steps, newton_per_step refines each step. A short path
  // is enough for z near 0 and a hard point near the branch cut needs the default or more.
  const auto zr = pluss::make_series({-0.36});
  const auto zi = pluss::make_series({0.0});
  for (int steps : {1, 4, 64}) {
    const auto w = delay::lambert_w0_complex(zr, zi, steps, 5);
    const std::complex<double> value(w.re.items<double>()[0], w.im.items<double>()[0]);
    std::cout << "path_steps = " << steps << "  residual = " << std::abs(value * std::exp(value) - std::complex<double>(-0.36, 0.0)) << "\n";
  }
}
