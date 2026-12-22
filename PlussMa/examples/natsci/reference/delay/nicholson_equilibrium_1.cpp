#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // N* = scale * ln(production / death): production 2, death 0.5, scale 1 gives ln 4.
  std::cout << delay::nicholson_equilibrium(0.5, 2.0, 1.0) << "  ln 4 = " << std::log(4.0) << "\n";
}
