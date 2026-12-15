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
  sonic::save("pair.wav", pluss::make_series({0.1f, 0.2f, 0.3f, 0.4f}).reshape({2, 2}), 8000);

  const auto [waveform, sample_rate] = sonic::load("pair.wav");

  std::cout << "left  " << values(waveform.select(0, 0)) << "\n";
  std::cout << "right " << values(waveform.select(0, 1)) << "\n";
  std::cout << "rate  " << sample_rate << "\n";
}
