#pragma once

#include <pluss/ma.h>

namespace sci {

// y'' = -y with y(0) = 1, y'(0) = 0 integrated to t_end with `steps` Runge-Kutta steps; returns {y, y'} at t_end.
pluss::Series oscillator(double t_end, std::int64_t steps);

}  // namespace sci
