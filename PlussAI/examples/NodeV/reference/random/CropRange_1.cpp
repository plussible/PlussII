#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::CropRange defaults;
  std::cout << "scale " << defaults.scale[0] << " to " << defaults.scale[1] << ", ratio " << defaults.ratio[0] << " to " << defaults.ratio[1] << "\n";
}
