#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::AffineRange defaults;
  std::cout << "degrees " << defaults.degrees << ", translate " << defaults.translate[0] << " " << defaults.translate[1]
            << ", scale " << defaults.scale[0] << " to " << defaults.scale[1] << ", shear " << defaults.shear << "\n";
}
