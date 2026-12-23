#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings3 = DataFrame({
      {"region", Shelf(pluss::make_note({"A", "A", "A", "B", "B", "B", "B"}))},
      {"amount", Shelf(pluss::make_series({10.0, 20.0, 20.0, 5.0, 5.0, 9.0, 9.0}))},
  });
  std::cout << readings3; std::cout << "\n";

  auto out3 = readings3.group().by({"region"}).mode_ties("amount");
  std::cout << out3; std::cout << "\n";
  return 0;
}
