#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    bad.set_("sales", Shelf(pluss::make_series({0.0, 0.0, 0.0})));
  } catch (const pluss::Error& e) {
    std::cout << "set_: " << e.message() << "\n";
  }
  return 0;
}
