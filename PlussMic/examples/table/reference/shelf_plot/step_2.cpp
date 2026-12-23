#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto price = Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}));
  auto tier = Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}));
  tier = tier.name("tier");

  auto chart = price.plot().step(tier);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
