#include <pluss/ai/sonic.h>

#include <filesystem>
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
  const pluss::Series wave = pluss::series::zeros({1, 1000}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  for (const auto e : {sonic::Encoding::Pcm8, sonic::Encoding::Pcm16, sonic::Encoding::Pcm24,
                       sonic::Encoding::Pcm32, sonic::Encoding::Float32, sonic::Encoding::Float64}) {
    sonic::save("x.wav", wave, 8000, e);
    std::cout << name(sonic::info("x.wav").encoding) << " " << std::filesystem::file_size("x.wav") << " bytes\n";
  }
}
