#include "10_edit_loop/calc.h"

namespace calc {

std::string version() { return "v1"; }

double tax(double income) { return income * 0.20; }

}  // namespace calc
