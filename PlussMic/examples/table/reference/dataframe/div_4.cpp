#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"x", Shelf(pluss::make_series({100.0, 200.0}))},
      {"y", Shelf(pluss::make_series({50.0, 25.0}))},
  }, Shelf(pluss::make_note({"p", "q"})));

  auto divisors = Shelf(pluss::make_series({4.0, 5.0}));
  auto out_shelf = values.div(divisors, Axis::Feature);
  std::cout << out_shelf; std::cout << "\n";
  return 0;
}
