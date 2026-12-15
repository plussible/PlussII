#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // By hand: five objects of two pictures, 3 and 2 of them.
  const auto packed = pluss::make_series({0.0f, 1.0f, 1.0f, 3.0f, 3.0f,
                                          1.0f, 0.0f, 0.0f, 2.0f, 2.0f,
                                          0.0f, 4.0f, 4.0f, 6.0f, 6.0f,
                                          2.0f, 1.0f, 2.0f, 5.0f, 6.0f,
                                          1.0f, 0.0f, 0.0f, 1.0f, 1.0f}).reshape({5, 5});
  const auto each = insight::split_objects(packed, pluss::make_series({3, 2}).to(pluss::ScalarType::Int64));
  std::cout << values(each[0].boxes) << " | " << values(each[1].boxes) << "\n";
}
