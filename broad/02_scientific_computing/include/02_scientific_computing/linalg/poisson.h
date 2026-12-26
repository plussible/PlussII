#pragma once

#include <pluss/ma.h>

namespace sci {

// 1-D Poisson system (2 on the diagonal, -1 beside it), right-hand side 1, by conjugate gradients.
pluss::Series poisson_solution(std::int64_t n, std::int64_t* iterations);

}  // namespace sci
