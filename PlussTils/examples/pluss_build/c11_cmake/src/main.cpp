#include <records/records.h>
#include <stock/stock.h>

#include <iostream>

int main() { std::cout << SHOP_NAME << ": " << units_in_stock(10, 4) << " units, records level " << records_level() << "\n"; }
