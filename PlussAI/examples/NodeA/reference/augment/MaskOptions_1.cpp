#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::MaskOptions o;
  std::cout << "max_width " << o.max_width << ", value " << o.value << ", each " << o.each << ", seed " << o.seed << "\n";
  // A width of 0 changes nothing.
  std::cout << sonic::mask_time(pluss::series::ones({2, 4}), o).sum().item<float>() << "\n";
}
