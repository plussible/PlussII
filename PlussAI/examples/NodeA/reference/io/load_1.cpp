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
  sonic::save("beep.wav", pluss::make_series({0.0f, 0.5f, -0.5f, 0.25f}), 8000);

  const sonic::Audio audio = sonic::load("beep.wav");

  std::cout << "rate " << audio.sample_rate << "\n";
  std::cout << "shape " << audio.waveform.sizes() << "\n";
  std::cout << "type " << audio.waveform.dtype() << "\n";
  std::cout << values(audio.waveform) << "\n";
}
