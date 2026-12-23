#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}));
  auto short_groups = Shelf(pluss::make_note({"A", "B"}));
  try {
    auto bad = values.ts().grouped(short_groups, 2);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
