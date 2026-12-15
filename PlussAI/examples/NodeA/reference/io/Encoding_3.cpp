#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;
std::string name(sonic::Encoding e) {
  switch (e) {
    case sonic::Encoding::Same: return "Same";
    case sonic::Encoding::Pcm8: return "Pcm8";
    case sonic::Encoding::Pcm16: return "Pcm16";
    case sonic::Encoding::Pcm24: return "Pcm24";
    case sonic::Encoding::Pcm32: return "Pcm32";
    case sonic::Encoding::Float32: return "Float32";
    case sonic::Encoding::Float64: return "Float64";
  }
  return "?";
}

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  // Re-write a file in a smaller encoding.
  sonic::save("master.wav", pluss::make_series({0.25f, -0.25f}), 48000);
  const sonic::Audio audio = sonic::load("master.wav");

  sonic::save("small.wav", audio.waveform, audio.sample_rate, sonic::Encoding::Pcm16);

  std::cout << name(sonic::info("master.wav").encoding) << " -> " << name(sonic::info("small.wav").encoding) << "\n";
  std::cout << values(sonic::load("small.wav").waveform) << "\n";
}
