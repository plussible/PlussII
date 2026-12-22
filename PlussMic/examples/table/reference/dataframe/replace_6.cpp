#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.replace("Kumasi", "Kumasi City");
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
