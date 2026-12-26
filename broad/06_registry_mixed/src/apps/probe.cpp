#include <iostream>
#include "05_catalog_ragged_options/chain/chains.h"
#include "06_registry_mixed/book/daybook.h"
int main() {
  auto days = chains::split_days(pluss::table::DataFrame::load_csv("../data/market/options.csv"));
  std::cout << days.size() << " days\n";
  auto book = daybook::from_days(days, 0, 250);
  std::cout << book.nfields() << " fields, " << book.nstate() << " states\n";
}
