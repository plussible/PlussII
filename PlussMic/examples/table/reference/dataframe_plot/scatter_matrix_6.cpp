#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto single = DataFrame({
      {"revenue", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });

  try {
    auto bad = single.plot().scatter_matrix();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
