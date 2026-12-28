#pragma once

#include <pricing/price.h>

namespace report {

// One line that says what a basket of prices comes to once the tax is added.
void print_basket(const pluss::Series& prices, double rate);

}  // namespace report
