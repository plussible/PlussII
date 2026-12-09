#pragma once

// Second-order filters, designed as in the Audio EQ Cookbook.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// `q` sets how sharp the corner is; 0.707 is as flat as a second-order filter can be. Frequencies are in hertz.
::pluss::Series lowpass(const ::pluss::Series& waveform, std::int64_t sample_rate, double cutoff, double q = 0.707);
::pluss::Series highpass(const ::pluss::Series& waveform, std::int64_t sample_rate, double cutoff, double q = 0.707);
::pluss::Series bandpass(const ::pluss::Series& waveform, std::int64_t sample_rate, double centre, double q = 0.707);
::pluss::Series bandreject(const ::pluss::Series& waveform, std::int64_t sample_rate, double centre, double q = 0.707);
// Everything above (or below) `corner` raised or lowered by `gain_db` decibels.
::pluss::Series treble(const ::pluss::Series& waveform, std::int64_t sample_rate, double gain_db, double corner = 3000.0,
                       double q = 0.707);
::pluss::Series bass(const ::pluss::Series& waveform, std::int64_t sample_rate, double gain_db, double corner = 100.0,
                     double q = 0.707);

}  // namespace pluss::ai::audible
