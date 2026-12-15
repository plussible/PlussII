#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Objects of several pictures are told apart by the counts a batch of detection data carries.
  const auto packed = pluss::make_series({1.0f, 0.0f, 0.0f, 5.0f, 5.0f,
                                          2.0f, 1.0f, 1.0f, 6.0f, 6.0f,
                                          1.0f, 2.0f, 2.0f, 4.0f, 4.0f}).reshape({3, 5});
  const auto counts = pluss::make_series({2, 1}).to(pluss::ScalarType::Int64);
  const auto per_picture = insight::split_objects(packed, counts);
  for (const auto& objects : per_picture) std::cout << shape(objects.boxes) << " labels " << values(objects.labels) << "\n";
}
