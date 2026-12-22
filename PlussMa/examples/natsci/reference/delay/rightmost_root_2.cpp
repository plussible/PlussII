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
  // Three lanes at once. A negative real part means the equilibrium is stable; each root is checked against the characteristic equation.
  const auto a = pluss::make_series({0.0, 0.0, 1.0});
  const auto b = pluss::make_series({1.0, 2.0, 2.0});
  const auto tau = pluss::make_series({1.0, 1.0, 0.5});
  const auto root = delay::rightmost_root(a, b, tau);
  const auto re = root.re.items<double>(), im = root.im.items<double>();
  for (std::size_t i = 0; i < re.size(); ++i) {
    const std::complex<double> l(re[i], im[i]);
    const double residual = std::abs(l + a.items<double>()[i] + b.items<double>()[i] * std::exp(-l * tau.items<double>()[i]));
    std::cout << "lane " << i << "  root = (" << re[i] << ", " << im[i] << ")  " << (re[i] < 0 ? "stable" : "unstable") << "  residual = " << residual << "\n";
  }
}
