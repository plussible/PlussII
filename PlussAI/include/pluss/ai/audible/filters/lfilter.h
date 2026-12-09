#pragma once

// Linear recursive filtering along time.

#include <pluss/core.h>

namespace pluss::ai::audible {

// a[0] y[t] = b[0] x[t] + b[1] x[t-1] + ... - a[1] y[t-1] - ..., starting from silence, on [..., samples]. The two
// lists have the same length. With `clip` the result is held to [-1, 1], which torchaudio does unless told not to.
// Differentiable in the waveform. Runs where the waveform is: no sample-by-sample loop.
::pluss::Series lfilter(const ::pluss::Series& waveform, ::pluss::RangeView<double> a, ::pluss::RangeView<double> b,
                        bool clip = false);

}  // namespace pluss::ai::audible
