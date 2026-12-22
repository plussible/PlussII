#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto city_valid = pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool);
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "", "Tema", "", "Kumasi"}), city_valid)},
  });
  DataFrame bad;
  try {
    auto partially_filled = bad.bfill(1);
  } catch (const pluss::Error& e) {
    std::cout << "bfill: " << e.message() << "\n";
  }
  return 0;
}
