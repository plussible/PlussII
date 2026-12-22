#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto blocks = bad.matrix();
  } catch (const pluss::Error& e) {
    std::cout << "matrix: " << e.message() << "\n";
  }
  return 0;
}
