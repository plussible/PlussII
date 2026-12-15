#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Two ways to space the bands, and dividing each filter by its width.
  const auto peaks = [](const sonic::MelOptions& o) {
    return values(sonic::mel_filters(201, 8000, o).argmax(0).to(pluss::ScalarType::Float32) * 20.0);
  };
  std::cout << "Htk    " << peaks({.n_mels = 8}) << "\n";
  std::cout << "Slaney " << peaks({.n_mels = 8, .scale = sonic::MelScale::Slaney}) << "\n";

  const auto tallest = [](sonic::MelNorm norm) {
    return values(sonic::mel_filters(201, 8000, {.n_mels = 8, .norm = norm}).amax(0));
  };
  std::cout << "heights, none   " << tallest(sonic::MelNorm::None) << "\n";
  std::cout << "heights, Slaney " << tallest(sonic::MelNorm::Slaney) << "\n";
}
