#include <iostream>
#include "05_catalog_ragged_options/chain/chains.h"
int main() {
  auto days = chains::split_days(pluss::table::DataFrame::load_csv("../data/market/options.csv"));
  std::cout << days.size() << " days, first " << days.front().date << ", calls " << days.front().call_iv.size() << ", puts " << days.front().put_iv.size() << "\n";
}
