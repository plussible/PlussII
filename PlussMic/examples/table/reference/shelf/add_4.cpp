#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto too_short = Shelf(pluss::make_series({1.0, 2.0}));
  try {
    auto bad = prices.add(too_short);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
