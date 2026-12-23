#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto single_row = DataFrame({
      {"level", Shelf(pluss::make_series({10.0}))},
  });

  try {
    auto bad = single_row.plot().lag("level");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
