#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto blocks = orders.matrix();
  auto numeric_matrix = blocks.as_series();
  std::cout << numeric_matrix.sizes()[0] << " x " << numeric_matrix.sizes()[1] << "\n";
  return 0;
}
