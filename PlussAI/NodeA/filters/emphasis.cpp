#include "pluss/ai/audible/filters/emphasis.h"

#include "pluss/ai/audible/filters/lfilter.h"

namespace pluss::ai::audible {

Series preemphasis(const Series& waveform, double coefficient) {
  return lfilter(waveform, {1.0, 0.0}, {1.0, -coefficient});
}

Series deemphasis(const Series& waveform, double coefficient) {
  return lfilter(waveform, {1.0, -coefficient}, {1.0, 0.0});
}

}  // namespace pluss::ai::audible
