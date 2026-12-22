#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"units",      Shelf(pluss::make_series({2, 5, 1}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0}))},
  }, Shelf(pluss::make_note({"o1", "o2", "o3"})));

  auto avg_price = orders.fold([](const DataFrame& f) {
    return f.features({"unit_price"}).mean();
  }, ResultShape::Reduce);
  std::cout << avg_price; std::cout << "\n";
  return 0;
}
