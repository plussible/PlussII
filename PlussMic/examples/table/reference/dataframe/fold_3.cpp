#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"units",      Shelf(pluss::make_series({2, 5, 1}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0}))},
  }, Shelf(pluss::make_note({"o1", "o2", "o3"})));
  DataFrame bad;
  try {
    auto revenue = bad.fold([](const DataFrame& f) {
      return f.features("units") * f.features("unit_price");
    }, ResultShape::Preserve);
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
