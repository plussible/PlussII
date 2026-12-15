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
  const pluss::Series codes = pluss::make_series({0, 128, 255}).to(pluss::ScalarType::Int64);
  const auto attempt = [&](std::int64_t levels, pluss::ScalarType type) {
    try {
      sonic::mulaw_decode(codes, levels, type);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(1, pluss::ScalarType::Float32);
  attempt(256, pluss::ScalarType::Int32);
  std::cout << values(sonic::mulaw_decode(codes)) << "\n";
}
