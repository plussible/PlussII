#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), 3.0, 0.0}),
                  pluss::make_series({true, true, true, false}, pluss::ScalarType::Bool))},
      {"b", Shelf(pluss::make_note({"x", "y", "", "z"}),
                  pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool))},
  });
  DataFrame bad;
  try {
    std::cout << bad.invalid();
  } catch (const pluss::Error& e) {
    std::cout << "invalid: " << e.message() << "\n";
  }
  return 0;
}
