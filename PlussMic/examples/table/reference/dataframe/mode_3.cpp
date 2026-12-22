#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto status_valid = pluss::make_series({true, false, false, false, true, false}, pluss::ScalarType::Bool);
  auto shipments = DataFrame({
      {"status", Shelf(pluss::make_note({"shipped", "", "", "", "paid", ""}), status_valid)},
  });

  auto common_status = shipments.mode();
  std::cout << common_status; std::cout << "\n";

  auto common_status_with_nulls = shipments.mode(false);
  std::cout << common_status_with_nulls; std::cout << "\n";
  return 0;
}
