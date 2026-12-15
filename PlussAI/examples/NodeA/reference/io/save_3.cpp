#include <pluss/ai/sonic.h>

#include <filesystem>
#include <iomanip>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // The same floating samples in every encoding: fewer bits, more rounding.
  const pluss::Series wave = pluss::make_series({0.1234567, -0.7654321});
  const struct {
    sonic::Encoding encoding;
    const char* name;
  } encodings[] = {{sonic::Encoding::Pcm8, "Pcm8"},       {sonic::Encoding::Pcm16, "Pcm16"},
                   {sonic::Encoding::Pcm24, "Pcm24"},     {sonic::Encoding::Pcm32, "Pcm32"},
                   {sonic::Encoding::Float32, "Float32"}, {sonic::Encoding::Float64, "Float64"}};

  std::cout << std::setprecision(8);
  for (const auto& e : encodings) {
    sonic::save("same.wav", wave, 8000, e.encoding);
    const pluss::Series back = sonic::load("same.wav").waveform.to(pluss::ScalarType::Float64);
    std::cout << e.name << ": bytes " << std::filesystem::file_size("same.wav") << ", largest error "
              << (back.flatten() - wave).abs().max().item<double>() << "\n";
  }
}
