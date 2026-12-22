#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 50.0}))},
  }, Shelf(pluss::make_note({"a", "b", "c"})));

  auto right = DataFrame({
      {"amount", Shelf(pluss::make_series({4.0, 5.0, 2.0}))},
  }, Shelf(pluss::make_note({"x", "y", "z"})));

  auto out = left.div(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
