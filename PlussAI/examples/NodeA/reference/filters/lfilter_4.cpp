#include <pluss/ai/sonic.h>

#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const pluss::Series wave = pluss::make_series({1.0f, 0.0f});
  const auto attempt = [](const pluss::Series& x, const std::vector<double>& a, const std::vector<double>& b) {
    try {
      sonic::lfilter(x, a, b);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, {1.0, 0.5}, {1.0});
  attempt(wave, {}, {});
  attempt(wave, {0.0, 1.0}, {1.0, 0.0});
  attempt(wave.to(pluss::ScalarType::Int16), {1.0}, {1.0});
}
