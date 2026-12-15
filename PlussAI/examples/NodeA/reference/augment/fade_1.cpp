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
  const pluss::Series wave = pluss::series::ones({5});

  std::cout << values(sonic::fade(wave, {.in_samples = 5})) << "\n";
  std::cout << values(sonic::fade(wave, {.out_samples = 5})) << "\n";
  std::cout << values(sonic::fade(wave, {.in_samples = 2, .out_samples = 2})) << "\n";
}
