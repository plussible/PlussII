#pragma once

#include <pluss/ma.h>

namespace sci {

// The integral of the standard normal density over [a, b] by adaptive quadrature.
double normal_mass(double a, double b);

}  // namespace sci
