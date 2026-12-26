#pragma once

#include <string>

namespace calc {

// Returns the version label of the implementation.
std::string version();

// Applies a simple tax schedule.
double tax(double income);

}  // namespace calc
