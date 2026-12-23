#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"level", Shelf(pluss::make_series({10.0, 10.5, 11.0, 10.8, 11.2, 11.5, 11.3, 11.8}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().lag("level");
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
