#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().step("tier", "price");
  } catch (const pluss::Error& e) {
    std::cout << "step: " << e.message() << "\n";
  }
  return 0;
}
