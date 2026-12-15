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
  // Values outside -1..1 give codes outside 0..levels-1; hold them first if the signal may be louder.
  const pluss::Series loud = pluss::make_series({-2.0f, 2.0f});
  std::cout << "as they are " << values(sonic::mulaw_encode(loud)) << "\n";
  std::cout << "held        " << values(sonic::mulaw_encode(loud.clamp(-1.0, 1.0))) << "\n";

  const auto attempt = [](const pluss::Series& x, std::int64_t levels) {
    try {
      sonic::mulaw_encode(x, levels);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(loud, 1);
  attempt(loud.to(pluss::ScalarType::Int32), 256);
}
