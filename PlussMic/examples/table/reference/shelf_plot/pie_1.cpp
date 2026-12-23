#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto spend = Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}));
  spend = spend.name("spend");

  auto category = Shelf(pluss::make_note({"Engineering", "Sales", "Support", "Marketing"}));
  category = category.name("category");

  auto chart = spend.plot().pie(category);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
