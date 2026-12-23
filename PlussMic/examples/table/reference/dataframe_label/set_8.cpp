#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto sorted = orders.labels().set(DataFrame::SetLabelOptions{.features = {"region"}, .sort = true});
  std::cout << sorted; std::cout << "\n";
  return 0;
}
