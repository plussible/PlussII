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
  // Without an encoding the file keeps the waveform's own type.
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f});
  const struct {
    pluss::ScalarType type;
    pluss::Series samples;
  } cases[] = {
      {pluss::ScalarType::UInt8, pluss::make_series({128, 192}).to(pluss::ScalarType::UInt8)},
      {pluss::ScalarType::Int16, pluss::make_series({0, 16384}).to(pluss::ScalarType::Int16)},
      {pluss::ScalarType::Int32, pluss::make_series({0, 1073741824}).to(pluss::ScalarType::Int32)},
      {pluss::ScalarType::Float32, wave},
      {pluss::ScalarType::Float64, wave.to(pluss::ScalarType::Float64)},
      {pluss::ScalarType::Float16, wave.to(pluss::ScalarType::Float16)},
      {pluss::ScalarType::BFloat16, wave.to(pluss::ScalarType::BFloat16)},
  };
  for (const auto& c : cases) {
    sonic::save("kept.wav", c.samples, 8000);
    std::cout << c.type << " -> " << values(sonic::load("kept.wav", false).waveform) << "\n";
  }
}
