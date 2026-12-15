#include <pluss/ai/sonic.h>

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

int main() {
  // Same is the default: the waveform's type decides, and the file records what was chosen.
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f});
  sonic::save("float.wav", wave, 8000, sonic::Encoding::Same);
  sonic::save("short.wav", wave.to(pluss::ScalarType::Int16), 8000);

  std::cout << name(sonic::info("float.wav").encoding) << "\n";
  std::cout << name(sonic::info("short.wav").encoding) << "\n";
}
