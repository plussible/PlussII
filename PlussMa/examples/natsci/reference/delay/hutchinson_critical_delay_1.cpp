#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // tau* = pi / (2 r): the delay at which the equilibrium K of the delayed logistic loses stability.
  for (double r : {0.5, 1.0, 2.0})
    std::cout << "r = " << r << "  critical delay = " << delay::hutchinson_critical_delay(r) << "\n";
}
