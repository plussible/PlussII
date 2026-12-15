#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <string>
#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  sonic::save("count.wav", pluss::make_series({0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f}), 8000);

  std::cout << "middle   " << values(sonic::load("count.wav", true, 2, 3).waveform) << "\n";
  std::cout << "to end   " << values(sonic::load("count.wav", true, 4).waveform) << "\n";
  std::cout << "too many " << values(sonic::load("count.wav", true, 4, 100).waveform) << "\n";
  std::cout << "past end " << sonic::load("count.wav", true, 100).waveform.sizes() << "\n";
}
