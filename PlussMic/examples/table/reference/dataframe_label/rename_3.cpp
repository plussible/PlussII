#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});

  try {
    auto out = orders.labels().rename({{"region", "area"}});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
