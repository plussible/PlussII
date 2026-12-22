#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

    auto points = DataFrame({
        {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
        {"y", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
        {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0}))},
    });
    DataFramePlotOptions options;
    options.width = 900.0;
  DataFrame bad;
  try {
      auto chart = bad.plot3d(options).scatter("x", "y", "z");
  } catch (const pluss::Error& e) {
    std::cout << "plot3d: " << e.message() << "\n";
  }
  return 0;
}
