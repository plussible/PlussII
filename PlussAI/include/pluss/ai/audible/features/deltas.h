#pragma once

// How features change from frame to frame.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// The local slope of [..., frames] over `window` frames (at least 3); the ends repeat the edge value.
::pluss::Series deltas(const ::pluss::Series& features, std::int64_t window = 5);

}  // namespace pluss::ai::audible
