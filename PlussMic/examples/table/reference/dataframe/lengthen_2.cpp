#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"id",        Shelf(pluss::make_series({1, 2}))},
      {"q1_sales",  Shelf(pluss::make_series({100.0, 150.0}))},
      {"q2_sales",  Shelf(pluss::make_series({110.0, 130.0}))},
  });
  auto same_result = wide.lengthen({"id"});
  std::cout << same_result << "\n";
  return 0;
}
