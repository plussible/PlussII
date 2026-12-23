#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto decimal = DataFrame({{"v", Shelf(pluss::make_series({2, 4, 8}))}})
      .labels().set(Shelf(pluss::make_series({0.5, 1.25, 2.5})));
  auto by_double = decimal.case_study().labels(1.25);
  std::cout << by_double; std::cout << "\n";
  return 0;
}
