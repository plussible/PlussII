#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto wide = DataFrame({
      {"id",        Shelf(pluss::make_series({1, 2}))},
      {"q1_sales",  Shelf(pluss::make_series({100.0, 150.0}))},
      {"q2_sales",  Shelf(pluss::make_series({110.0, 130.0}))},
  });
  std::cout << wide; std::cout << "\n";
  auto long_form = wide.lengthen({"id"}, {"q1_sales", "q2_sales"}, "quarter", "sales");
  std::cout << long_form; std::cout << "\n";
  return 0;
}
