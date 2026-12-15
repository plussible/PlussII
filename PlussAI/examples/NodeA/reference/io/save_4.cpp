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
  // Values outside -1..1 are held at the ends in integer files and kept as they are in floating files.
  const pluss::Series loud = pluss::make_series({-1.5f, -1.0f, 1.0f, 1.5f});

  sonic::save("integer.wav", loud, 8000, sonic::Encoding::Pcm16);
  sonic::save("floating.wav", loud, 8000, sonic::Encoding::Float32);

  std::cout << "Pcm16   " << values(sonic::load("integer.wav", false).waveform) << "\n";
  std::cout << "Float32 " << values(sonic::load("floating.wav").waveform) << "\n";
}
