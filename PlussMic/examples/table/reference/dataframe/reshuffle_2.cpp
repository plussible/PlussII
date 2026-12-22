#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto reordered_features = orders.reshuffle(Axis::Feature, 42);
  std::cout << reordered_features.nfeatures() << "\n";
  std::cout << reordered_features.reorder(orders.features()).equals(orders) << "\n";
  return 0;
}
