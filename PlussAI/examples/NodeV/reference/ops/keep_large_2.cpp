#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

int main() {
  // The count of boxes that stay as the limit rises: all three are 10 pixels wide and tall.
  for (const double limit : {5.0, 10.0, 10.5}) {
    std::cout << "min_size " << limit << ": " << insight::ops::keep_large(boxes3(), limit).size(0) << " of " << boxes3().size(0) << "\n";
  }
}
