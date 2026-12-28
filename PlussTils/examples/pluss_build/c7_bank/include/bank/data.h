#pragma once

#include <pluss/pluss.h>

namespace bank {

// The balances of every account, in whole currency units.
pluss::Series balances();

// The size of every loan, in whole currency units.
pluss::Series loans();

}  // namespace bank
