#include "pluss/ai/sonic/augment/gain.h"

#include "../core/waveform.h"

#include <cmath>

namespace pluss::ai::sonic {

Series gain(const Series& waveform, double db) {
  const ScalarType type = detail::working_type(waveform, "sonic::gain");
  return (waveform.to(type) * std::pow(10.0, db / 20.0)).to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::sonic
