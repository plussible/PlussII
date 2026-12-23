#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"South", "South", "North", "North"}))},
      {"amount", Shelf(pluss::make_series({120.0, 80.0, 250.0, 100.0}))},
  });

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .min();
  std::cout << out; std::cout << "\n";
  return 0;
}
