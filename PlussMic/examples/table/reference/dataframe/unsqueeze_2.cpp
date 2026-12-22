#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });
  auto labeled_atlas = orders.unsqueeze(Shelf(pluss::make_note({"train"})));
  std::cout << labeled_atlas.axis0_labels().has_value() << "\n";
  return 0;
}
