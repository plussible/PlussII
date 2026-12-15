#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // A picture with no objects has a count of 0 and an empty list.
  const auto packed = pluss::make_series({0.0f, 1.0f, 1.0f, 3.0f, 3.0f}).reshape({1, 5});
  const auto each = insight::split_objects(packed, pluss::make_series({0, 1}).to(pluss::ScalarType::Int64));
  std::cout << each[0].boxes.size(0) << " " << each[1].boxes.size(0) << "\n";
}
