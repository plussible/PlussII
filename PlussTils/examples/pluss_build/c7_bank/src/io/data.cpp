#include <bank/data.h>

namespace bank {

pluss::Series balances() { return pluss::make_series({1200.0, 87.5, 15000.0, 430.0, 9800.0, 52.0}); }

pluss::Series loans() { return pluss::make_series({5000.0, 12000.0, 800.0, 25000.0}); }

}  // namespace bank
