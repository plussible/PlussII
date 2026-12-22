#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units",    Shelf(pluss::make_series({2, 1, 4}))},
  });

  auto logistics = DataFrame({
      {"warehouse",  Shelf(pluss::make_note({"WH-Accra", "WH-Tema", "WH-Kumasi"}))},
      {"ship_days",  Shelf(pluss::make_series({2, 3, 5}))},
  });
  DataFrame bad;
  try {
    auto out = bad.join(logistics);
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
