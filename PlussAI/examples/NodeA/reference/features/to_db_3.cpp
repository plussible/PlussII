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
  // Two spectrograms in a batch, [2, 1, 2, 2]: each keeps 30 dB below its own loudest value.
  const pluss::Series x = pluss::make_series({1000.0f, 1.0f, 0.001f, 10.0f, 1.0f, 0.1f, 0.00001f, 0.01f}).reshape({2, 1, 2, 2});

  const pluss::Series db = sonic::to_db(x, 2.0, 1.0, 1e-10, 30.0);

  std::cout << values(db.select(0, 0)) << "\n";
  std::cout << values(db.select(0, 1)) << "\n";
}
