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
  // Complex and negative arguments: W(i), and W(-1/e) = -1 at the branch point. Each result is checked by substituting it back into w e^w.
  const double branch = -std::exp(-1.0);
  const auto zr = pluss::make_series({0.0, branch, -0.2});
  const auto zi = pluss::make_series({1.0, 0.0, 0.0});
  const auto w = delay::lambert_w0_complex(zr, zi);
  const auto re = w.re.items<double>(), im = w.im.items<double>();
  for (std::size_t i = 0; i < re.size(); ++i) {
    const std::complex<double> value(re[i], im[i]);
    const std::complex<double> back = value * std::exp(value);
    std::cout << "z = (" << zr.items<double>()[i] << ", " << zi.items<double>()[i] << ")  W = (" << re[i] << ", " << im[i] << ")  |w e^w - z| = "
              << std::abs(back - std::complex<double>(zr.items<double>()[i], zi.items<double>()[i])) << "\n";
  }
}
