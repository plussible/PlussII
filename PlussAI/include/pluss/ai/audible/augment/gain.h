#pragma once

// Making a signal louder or quieter.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// The waveform amplified by `db` decibels. Nothing is clipped.
::pluss::Series gain(const ::pluss::Series& waveform, double db);

}  // namespace pluss::ai::audible
