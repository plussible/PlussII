#pragma once

// Scoring a signal a model made against the true one. Both take [..., samples] and give [...] in decibels; both are
// differentiable, so their negative can be trained on.

#include <pluss/core.h>

namespace pluss::ai::audible {

// Signal to noise ratio: 10 log10(|truth|^2 / |truth - estimate|^2).
::pluss::Series snr(const ::pluss::Series& estimate, const ::pluss::Series& truth);

// Scale-invariant signal to distortion ratio: the estimate's volume does not count.
::pluss::Series si_sdr(const ::pluss::Series& estimate, const ::pluss::Series& truth);

}  // namespace pluss::ai::audible
