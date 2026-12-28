#pragma once

#include <pluss/pluss.h>

namespace tools {

// The readings every tool works on.
inline pluss::Series readings() { return pluss::make_series({4.0, 8.0, 15.0, 16.0, 23.0, 42.0}); }

}  // namespace tools
