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
  const pluss::Series mono = pluss::make_series({0.0f, 0.5f, -0.5f});
  const pluss::Series stereo = pluss::make_series({0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 0.25f}).reshape({2, 3});

  sonic::save("mono.wav", mono, 8000);
  sonic::save("stereo.wav", stereo, 44100);

  for (const char* path : {"mono.wav", "stereo.wav"}) {
    const sonic::Audio audio = sonic::load(path);
    std::cout << path << " " << audio.sample_rate << " " << audio.waveform.sizes() << "\n";
    std::cout << values(audio.waveform) << "\n";
  }
}
