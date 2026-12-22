#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"units",      Shelf(pluss::make_series({2, 5, 1}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0}))},
  }, Shelf(pluss::make_note({"o1", "o2", "o3"})));
  std::cout << orders; std::cout << "\n";
  auto out = orders.flow([](const DataFrame& f) {
    auto filtered = f.filter(f.features("units") >= 2);
    return filtered.insert(filtered.nfeatures(), "revenue",
                            filtered.features("units") * filtered.features("unit_price"));
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
