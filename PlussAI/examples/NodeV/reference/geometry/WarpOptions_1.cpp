#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::WarpOptions defaults;
  std::cout << "mode Nearest " << (defaults.mode == insight::InterpolationMode::Nearest) << ", expand " << defaults.expand
            << ", fill values " << defaults.fill.size() << ", centre set " << defaults.center.has_value() << "\n";
}
