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
  // The mode and antialias toggle, on the same shrink.
  const auto nearest = insight::resize(numbers(), {2, 3}, {.mode = insight::InterpolationMode::Nearest});
  const auto exact = insight::resize(numbers(), {2, 3}, {.mode = insight::InterpolationMode::NearestExact});
  const auto cubic = insight::resize(numbers(), {2, 3}, {.mode = insight::InterpolationMode::Bicubic});
  const auto plain = insight::resize(numbers(), {2, 3}, {.antialias = false});
  std::cout << "Nearest      " << values(nearest) << "\nNearestExact " << values(exact) << "\nBicubic      " << values(cubic)
            << "\nno antialias " << values(plain) << "\n";
}
