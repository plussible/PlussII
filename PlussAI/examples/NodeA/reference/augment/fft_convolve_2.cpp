#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// Three decimals, so that the rounding noise of a transform does not show.
pluss::Series rounded(const pluss::Series& x) { return (x * 1000.0f).round() / 1000.0f + 0.0f; }

int main() {
  const pluss::Series signal = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f});
  const pluss::Series response = pluss::make_series({1.0f, 1.0f, 1.0f});

  std::cout << "Full  " << values(rounded(sonic::fft_convolve(signal, response, sonic::ConvolveMode::Full))) << "\n";
  std::cout << "Same  " << values(rounded(sonic::fft_convolve(signal, response, sonic::ConvolveMode::Same))) << "\n";
  std::cout << "Valid " << values(rounded(sonic::fft_convolve(signal, response, sonic::ConvolveMode::Valid))) << "\n";
}
