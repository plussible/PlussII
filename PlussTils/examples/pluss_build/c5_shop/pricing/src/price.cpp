#include <pricing/price.h>

namespace pricing {

pluss::Series with_tax(const pluss::Series& prices, double rate) { return prices * (1.0 + rate); }

}  // namespace pricing
