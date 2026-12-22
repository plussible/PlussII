#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });

  std::string_view fmt = "json";
  DataFrame bad;
  try {
    bad.save_as(fmt, "orders_out.json");
  } catch (const pluss::Error& e) {
    std::cout << "save_as: " << e.message() << "\n";
  }
  return 0;
}
