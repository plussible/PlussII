#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::SegmentationOptions defaults;
  std::cout << (defaults.mode == insight::ImageReadMode::Rgb) << " " << static_cast<bool>(defaults.transform) << "\n";
}
