#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Lines make it taller and its width is the widest line; scale multiplies both.
  for (const std::int64_t scale : {1, 2, 3}) {
    const auto size = insight::draw::text_size("ab\nc", scale);
    std::cout << "scale " << scale << ": " << size.x << " x " << size.y << "\n";
  }
}
