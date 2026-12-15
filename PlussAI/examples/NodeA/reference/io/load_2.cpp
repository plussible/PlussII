#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f, -0.5f});
  const struct {
    sonic::Encoding stored;
    const char* name;
  } files[] = {{sonic::Encoding::Pcm8, "pcm8"},       {sonic::Encoding::Pcm16, "pcm16"},
               {sonic::Encoding::Pcm24, "pcm24"},     {sonic::Encoding::Pcm32, "pcm32"},
               {sonic::Encoding::Float32, "float32"}, {sonic::Encoding::Float64, "float64"}};

  for (const auto& file : files) {
    const std::string path = std::string(file.name) + ".wav";
    sonic::save(path, wave, 8000, file.stored);

    const pluss::Series scaled = sonic::load(path).waveform;         // -1..1
    const pluss::Series kept = sonic::load(path, false).waveform;    // the file's own values

    std::cout << file.name << "\n";
    std::cout << "  scaled " << scaled.dtype() << ": " << values(scaled) << "\n";
    std::cout << "  kept   " << kept.dtype() << ": " << values(kept) << "\n";
  }
}
