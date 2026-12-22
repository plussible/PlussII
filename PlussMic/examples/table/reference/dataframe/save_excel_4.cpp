#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  DataFrame bad;
  try {
    bad.save_excel("orders_out.xlsx");
  } catch (const pluss::Error& e) {
    std::cout << "save_excel: " << e.message() << "\n";
  }
  return 0;
}
