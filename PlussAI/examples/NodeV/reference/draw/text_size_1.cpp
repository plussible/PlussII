#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto size = insight::draw::text_size("Hi 42");
  std::cout << size.x << " x " << size.y << "\n";
}
