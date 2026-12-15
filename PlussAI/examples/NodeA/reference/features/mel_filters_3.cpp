#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Only the range you care about, typed by a Config.
  const pluss::Series bank = sonic::mel_filters(201, 8000, {.n_mels = 6, .f_min = 300.0, .f_max = 3400.0},
                                                pluss::Config{}.with_dtype(pluss::ScalarType::Float64));

  std::cout << bank.dtype() << " " << shape(bank) << "\n";
  std::cout << "peaks " << values(bank.argmax(0).to(pluss::ScalarType::Float32) * 20.0) << "\n";
}
