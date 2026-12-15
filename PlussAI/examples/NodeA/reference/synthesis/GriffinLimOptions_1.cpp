#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::GriffinLimOptions o;
  std::cout << o.iterations << " rounds, momentum " << o.momentum << ", random start " << o.random_start << "\n";
  std::cout << "seed " << o.seed << ", length " << o.length << "\n";
}
