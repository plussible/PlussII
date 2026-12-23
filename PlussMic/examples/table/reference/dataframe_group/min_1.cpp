#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
  });

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .min();
  std::cout << out; std::cout << "\n";
  return 0;
}
