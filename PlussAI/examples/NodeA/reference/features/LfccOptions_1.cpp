#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::LfccOptions o;
  std::cout << o.n_lfcc << " of " << o.n_filters << " filters, f_min " << o.f_min << ", f_max " << o.f_max << "\n";
  std::cout << "natural log " << o.log_linear << ", orthonormal " << o.ortho << "\n";
}
