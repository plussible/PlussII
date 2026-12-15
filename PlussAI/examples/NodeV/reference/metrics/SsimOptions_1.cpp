#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::SsimOptions defaults;
  std::cout << defaults.peak << " " << defaults.window << " " << defaults.sigma << " " << defaults.k1 << " " << defaults.k2 << "\n";
}
