#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot3d().line("x", "y", "z");
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
