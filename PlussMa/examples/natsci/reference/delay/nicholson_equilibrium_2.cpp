#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // The scale multiplies the equilibrium; production at or below death gives zero or a negative value, i.e. no positive equilibrium and extinction.
  for (double production : {0.25, 0.5, 1.0, 4.0, 20.0})
    std::cout << "production = " << production << "  N* = " << delay::nicholson_equilibrium(0.5, production, 3.0) << "\n";
}
