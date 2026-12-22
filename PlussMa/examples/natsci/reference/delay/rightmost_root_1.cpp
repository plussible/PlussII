#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(8);
  // lambda + a + b e^{-lambda tau} = 0 with a = 0, b = pi/2, tau = 1: the root is exactly i pi/2, so the equilibrium sits on the stability boundary.
  const auto root = delay::rightmost_root(pluss::make_series({0.0}), pluss::make_series({std::acos(-1.0) / 2.0}), pluss::make_series({1.0}));
  std::cout << "real part = " << std::abs(root.re.items<double>()[0]) << "  imaginary part = " << root.im.items<double>()[0] << "  pi/2 = " << std::acos(-1.0) / 2.0 << "\n";
}
