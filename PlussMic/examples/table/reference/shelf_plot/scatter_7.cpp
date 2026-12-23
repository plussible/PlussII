#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  midterm = midterm.name("midterm");

  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  final_ = final_.name("final");
  Shelf bad;
  try {
    auto chart = bad.plot().scatter(midterm);
  } catch (const pluss::Error& e) {
    std::cout << "scatter: " << e.message() << "\n";
  }
  return 0;
}
