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
  // Build one yourself to keep a waveform and its rate together.
  const sonic::Audio click{pluss::make_series({1.0f, 0.0f, 0.0f}).reshape({1, 3}), 16000};

  sonic::save("click.wav", click.waveform, click.sample_rate);
  const sonic::Audio again = sonic::load("click.wav");

  std::cout << values(again.waveform) << " at " << again.sample_rate << "\n";
}
