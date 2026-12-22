#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto features = DataFrame({
      {"clean",     pluss::make_series(std::vector<double>{1.0, 2.0, 3.0, 4.0})},
      {"some_null", Shelf(pluss::make_series(std::vector<double>{5.0, 0.0, 7.0, 8.0}), pluss::make_series(std::vector<bool>{true, false, true, true}))},
      {"all_null",  Shelf(pluss::make_series(std::vector<double>{0.0, 0.0, 0.0, 0.0}), pluss::make_series(std::vector<bool>{false, false, false, false}))},
  });

  auto any_null_feature = features.shownull(Axis::Feature);
  std::cout << any_null_feature; std::cout << "\n";
  auto fully_null_feature = features.shownull(Axis::Feature, true);
  std::cout << fully_null_feature; std::cout << "\n";
  return 0;
}
