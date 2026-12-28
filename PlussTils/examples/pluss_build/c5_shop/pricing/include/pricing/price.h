#pragma once

#include <pluss/pluss.h>

namespace pricing {

// Each price plus a tax rate, such as 0.125 for 12.5 percent.
pluss::Series with_tax(const pluss::Series& prices, double rate);

}  // namespace pricing
