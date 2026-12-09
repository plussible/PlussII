#pragma once

// Adding noise at a chosen signal-to-noise ratio.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// waveform + noise, with the noise scaled so that the energies of each signal differ by `snr_db` decibels. The two have
// the same shape [..., samples]; `snr_db` is one number, or a Series shaped like the leading dimensions.
::pluss::Series add_noise(const ::pluss::Series& waveform, const ::pluss::Series& noise, double snr_db);
::pluss::Series add_noise(const ::pluss::Series& waveform, const ::pluss::Series& noise, const ::pluss::Series& snr_db);

}  // namespace pluss::ai::audible
