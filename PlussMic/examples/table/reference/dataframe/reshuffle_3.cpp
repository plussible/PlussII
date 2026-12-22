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
    auto reordered_features = bad.reshuffle(Axis::Feature, 42);
  } catch (const pluss::Error& e) {
    std::cout << "reshuffle: " << e.message() << "\n";
  }
  return 0;
}
