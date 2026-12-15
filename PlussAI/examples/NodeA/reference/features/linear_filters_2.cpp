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
  const pluss::Series bank = sonic::linear_filters(201, 8000, {.n_filters = 4, .f_min = 1000.0, .f_max = 3000.0},
                                                   pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  std::cout << bank.dtype() << " " << shape(bank) << "\n";
  std::cout << "peaks " << values(bank.argmax(0).to(pluss::ScalarType::Float32) * 20.0) << "\n";
}
