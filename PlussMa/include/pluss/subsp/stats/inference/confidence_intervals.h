#pragma once

#include "pluss/codem/codem.h"

namespace pluss::subsp::stats::inference::interval {

struct Proportion {
  double estimate = 0.0;  // successes / trials
  double lower = 0.0;
  double upper = 0.0;
};

// The Wilson score interval of a share of `successes` out of `trials` at confidence `level`. It stays inside [0, 1] and is usable when the
// share is 0 or 1, where the plain normal interval collapses. NaN when `trials` is 0.
CODEM_API Proportion wilson(double successes, double trials, double level = 0.95);

}  // namespace pluss::subsp::stats::inference::interval
