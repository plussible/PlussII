#pragma once

// Pre-emphasis, which lifts high frequencies before analysis, and its undoing.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

::pluss::Series preemphasis(const ::pluss::Series& waveform, double coefficient = 0.97);
::pluss::Series deemphasis(const ::pluss::Series& waveform, double coefficient = 0.97);

}  // namespace pluss::ai::audible
