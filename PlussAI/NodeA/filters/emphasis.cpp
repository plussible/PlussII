#include "pluss/ai/sonic/filters/emphasis.h"

#include "pluss/ai/sonic/filters/lfilter.h"

namespace pluss::ai::sonic {

Series preemphasis(const Series& waveform, double coefficient) {
  return lfilter(waveform, {1.0, 0.0}, {1.0, -coefficient});
}

Series deemphasis(const Series& waveform, double coefficient) {
  return lfilter(waveform, {1.0, -coefficient}, {1.0, 0.0});
}

}  // namespace pluss::ai::sonic
