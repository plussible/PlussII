#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // With seed 0, pluss's own sequence is used: seeding it once makes the whole program repeatable.
  pluss::rng_seed(7);
  const auto first = insight::random::crop(numbers(), {2, 3});
  pluss::rng_seed(7);
  const auto again = insight::random::crop(numbers(), {2, 3});
  std::cout << values(first) << "\n" << first.equal(again) << "\n";
}
