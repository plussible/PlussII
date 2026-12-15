#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Lists kept in vectors, and the gradient with respect to the waveform.
  const std::vector<double> a{1.0, -0.5};
  const std::vector<double> b{1.0, 0.0};

  pluss::Series wave = pluss::make_series({0.0f, 0.0f, 0.0f});
  wave.tracks_slope_(true);
  sonic::lfilter(wave, a, b).sum().reverse();

  std::cout << values(wave.sensitivity()) << "\n";
}
