#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw2 = DataFrame({
      {"a", Shelf(pluss::make_series({1, 2}))},
      {"b", Shelf(pluss::make_series({10, 20}))},
  }, Shelf(pluss::make_note({"x", "y"})));

  auto reference2 = DataFrame({
      {"a", Shelf(pluss::make_series({0, 0, 0}))},
      {"b", Shelf(pluss::make_series({0, 0, 0}))},
  }, Shelf(pluss::make_note({"x", "z", "y"})));

  auto conformed2 = raw2.conform(reference2);
  std::cout << conformed2; std::cout << "\n";
  return 0;
}
