#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto missing = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"quiz",    Shelf(pluss::make_series({10.0, 0.0, 8.0, 0.0}), pluss::make_series(std::vector<bool>{true, false, true, false}))},
      {"final",   Shelf(pluss::make_series({80.0, 75.0, 0.0, 90.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });

  DataFrame::DropOptions options;
  options.features = {"quiz", "final"};
  options.axis = Axis::Case;
  options.all = false;

  auto out = missing.dropnull(options);
  std::cout << out; std::cout << "\n";
  return 0;
}
