#pragma once

// Mu-law companding: loud and quiet sounds into a few levels.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// [-1, 1] to whole numbers 0 .. levels - 1 (Int64), and back.
::pluss::Series mulaw_encode(const ::pluss::Series& waveform, std::int64_t levels = 256);
::pluss::Series mulaw_decode(const ::pluss::Series& codes, std::int64_t levels = 256,
                             ::pluss::ScalarType type = ::pluss::ScalarType::Float32);

}  // namespace pluss::ai::audible
