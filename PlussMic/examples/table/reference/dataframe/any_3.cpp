#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto priority_valid = pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool);
  auto flags = DataFrame({
      {"is_priority", Shelf(pluss::make_series({true, false, false, false}, pluss::ScalarType::Bool), priority_valid)},
  });

  auto lenient = flags.any();
  std::cout << lenient; std::cout << "\n";

  auto strict = flags.any(false);
  std::cout << strict; std::cout << "\n";
  return 0;
}
