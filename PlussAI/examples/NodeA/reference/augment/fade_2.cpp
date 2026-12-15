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
  // Each row of a batch is faded alike, and the type is kept.
  const pluss::Series batch = pluss::series::ones({2, 4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  const pluss::Series faded = sonic::fade(batch, {.in_samples = 4});
  std::cout << faded.dtype() << " " << shape(faded) << "\n" << values(faded) << "\n";
}
