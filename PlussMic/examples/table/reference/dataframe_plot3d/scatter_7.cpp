#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Shelf(pluss::make_series({5.0, 3.0, 4.0, 2.0, 1.0}))},
      {"z", Shelf(pluss::make_series({2.0, 6.0, 3.0, 5.0, 4.0}))},
      {"mass",  Shelf(pluss::make_series({10.0, 40.0, 15.0, 55.0, 25.0}))},
      {"speed", Shelf(pluss::make_series({1.2, 3.4, 0.8, 4.1, 2.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot3d().scatter("x", "y", "z");
  } catch (const pluss::Error& e) {
    std::cout << "scatter: " << e.message() << "\n";
  }
  return 0;
}
