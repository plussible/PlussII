#include "pluss/ai/sonic/filters/emphasis.h"

#include "pluss/ai/sonic/filters/lfilter.h"

#include "../core/waveform.h"

namespace pluss::ai::sonic {

Series preemphasis(const Series& waveform, double coefficient) {
  (void)detail::working_type(waveform, "sonic::preemphasis");  // so that a refusal names this call
  return lfilter(waveform, {1.0, 0.0}, {1.0, -coefficient});
}

Series deemphasis(const Series& waveform, double coefficient) {
  (void)detail::working_type(waveform, "sonic::deemphasis");  // so that a refusal names this call
  return lfilter(waveform, {1.0, -coefficient}, {1.0, 0.0});
}

}  // namespace pluss::ai::sonic
