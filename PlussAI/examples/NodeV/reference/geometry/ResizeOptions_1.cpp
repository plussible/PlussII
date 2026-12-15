#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::ResizeOptions defaults;
  std::cout << "mode Bilinear " << (defaults.mode == insight::InterpolationMode::Bilinear) << ", antialias " << defaults.antialias << "\n";
}
