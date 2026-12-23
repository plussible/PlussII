#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbered = DataFrame({{"v", Shelf(pluss::make_series({4, 9, 16, 25}))}})
      .labels().set(Shelf(pluss::make_series({10, 20, 30, 40})));
  auto numeric = numbered.case_study().span(20, 30);
  std::cout << numeric; std::cout << "\n";
  return 0;
}
