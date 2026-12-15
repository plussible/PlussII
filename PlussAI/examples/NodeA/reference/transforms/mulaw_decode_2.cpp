#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // The largest error of a round trip shrinks as the levels grow. Decode with the levels you encoded with.
  const pluss::Series wave = pluss::series::linspace(-1.0, 1.0, 1001, pluss::ScalarType::Float64);
  for (const std::int64_t levels : {16, 256, 4096}) {
    const pluss::Series codes = sonic::mulaw_encode(wave, levels);
    const pluss::Series back = sonic::mulaw_decode(codes, levels, pluss::ScalarType::Float64);
    std::cout << levels << " levels: " << back.dtype() << ", largest error " << (back - wave).abs().max().item<double>()
              << "\n";
  }
}
