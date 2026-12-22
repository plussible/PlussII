#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series(std::vector<bool>{false, true, false}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  try {
    auto bad = masked.any(false);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
