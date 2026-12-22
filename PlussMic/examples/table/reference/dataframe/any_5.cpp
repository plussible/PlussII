#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto priority_valid = pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool);
  auto flags = DataFrame({
      {"is_priority", Shelf(pluss::make_series({true, false, false, false}, pluss::ScalarType::Bool), priority_valid)},
  });
  DataFrame bad;
  try {
    auto lenient = bad.any();
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
