#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region", true);
  auto out3 = labeled.labels().reset(DataFrame::ResetLabelOptions{.drop = true});
  std::cout << out3; std::cout << "\n";
  return 0;
}
