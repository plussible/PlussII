#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales3 = DataFrame(
      {{"region",  Shelf(pluss::make_note({"east", "west"}))},
       {"city",    Shelf(pluss::make_note({"Boston", "LA"}))},
       {"quarter", Shelf(pluss::make_note({"Q1", "Q2"}))},
       {"sales",   Shelf(pluss::make_series({10.0, 20.0}))}});
  auto grouped3 = sales3.labels().set({"region", "city", "quarter"}, true, "/");
  std::cout << grouped3; std::cout << "\n";

  auto swapped3 = grouped3.labels().swap("region", "quarter");
  std::cout << swapped3; std::cout << "\n";
  return 0;
}
