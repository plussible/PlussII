#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}});

  try {
    auto out = orders.feataxis().match("[");
  } catch (const pluss::Error& e) {
    std::cout << std::string(e.message()).substr(0, 46) << "...\n";
  }
  return 0;
}
