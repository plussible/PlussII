#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Use it to centre words: a 40 pixel wide picture and the left edge that centres "OK".
  const auto size = insight::draw::text_size("OK");
  std::cout << (40.0 - size.x) / 2.0 << "\n";
}
