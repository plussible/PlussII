#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // At the critical delay the linearised equation x' = -r x(t - tau) has the purely imaginary root i r (period 4 tau); rightmost_root finds it.
  const double r = 1.5;
  const double tau = delay::hutchinson_critical_delay(r);
  const auto root = delay::rightmost_root(pluss::make_series({0.0}), pluss::make_series({r}), pluss::make_series({tau}));
  std::cout << "tau* = " << tau << "\n";
  std::cout << "real part = " << std::abs(root.re.items<double>()[0]) << "  imaginary part = " << root.im.items<double>()[0] << "  (r = " << r << ")\n";
  std::cout << "period = " << 2.0 * 3.14159265358979323846 / root.im.items<double>()[0] << "  4 tau* = " << 4.0 * tau << "\n";
}
