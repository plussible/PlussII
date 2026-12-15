#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  const pluss::Series wave = pluss::make_series({-1.0f, -0.5f, 0.0f, 0.5f, 1.0f});

  const pluss::Series codes = sonic::mulaw_encode(wave);
  const pluss::Series back = sonic::mulaw_decode(codes);

  std::cout << "codes " << values(codes) << "\n";
  std::cout << "back  " << values(back) << "\n";
}
