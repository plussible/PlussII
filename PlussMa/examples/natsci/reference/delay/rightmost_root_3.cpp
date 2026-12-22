#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // Sweep the delay for x' = -x(t - tau): stable until tau = pi/2, where the real part crosses zero.
  const auto tau = pluss::make_series({0.5, 1.0, 1.5, std::acos(-1.0) / 2.0, 1.8, 2.5});
  const auto zeros = pluss::make_series({0.0, 0.0, 0.0, 0.0, 0.0, 0.0});
  const auto ones = pluss::make_series({1.0, 1.0, 1.0, 1.0, 1.0, 1.0});
  const auto root = delay::rightmost_root(zeros, ones, tau);
  const auto re = root.re.items<double>(), im = root.im.items<double>();
  for (std::size_t i = 0; i < re.size(); ++i)
    std::cout << "tau = " << tau.items<double>()[i] << "  Re = " << (std::abs(re[i]) < 1e-12 ? 0.0 : re[i]) << "  Im = " << im[i] << "\n";
}
