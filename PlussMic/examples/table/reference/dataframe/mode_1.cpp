#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "East", "West", "North", "East", "West"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 2, 3, 5, 2}))},
  });

  auto common = sales.mode();
  std::cout << common; std::cout << "\n";
  return 0;
}
