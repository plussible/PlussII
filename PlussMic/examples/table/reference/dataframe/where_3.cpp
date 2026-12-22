#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto mask_expr = orders.features("sales") >= 95.0;
  DataFrame bad;
  try {
    auto kept2 = bad.where(mask_expr);
  } catch (const pluss::Error& e) {
    std::cout << "where: " << e.message() << "\n";
  }
  return 0;
}
