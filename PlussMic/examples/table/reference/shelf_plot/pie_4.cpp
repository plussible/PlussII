#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto spend = Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}));
  spend = spend.name("spend");

  auto category = Shelf(pluss::make_note({"Engineering", "Sales", "Support", "Marketing"}));
  category = category.name("category");
  Shelf bad;
  try {
    auto chart = bad.plot().pie(category);
  } catch (const pluss::Error& e) {
    std::cout << "pie: " << e.message() << "\n";
  }
  return 0;
}
