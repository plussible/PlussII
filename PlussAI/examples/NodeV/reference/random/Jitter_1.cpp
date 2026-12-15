#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::Jitter defaults;
  std::cout << defaults.brightness << " " << defaults.contrast << " " << defaults.saturation << " " << defaults.hue << "\n";
}
