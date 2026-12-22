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
  // W(z) solves w e^w = z. For real z >= 0 it is real: W(1) is the omega constant 0.5671432904.
  const auto w = delay::lambert_w0_complex(pluss::make_series({0.0, 1.0, std::exp(1.0)}), pluss::make_series({0.0, 0.0, 0.0}));
  const auto re = w.re.items<double>(), im = w.im.items<double>();
  for (std::size_t i = 0; i < re.size(); ++i)
    std::cout << "W = " << re[i] << " + " << std::abs(im[i]) << " i\n";
}
