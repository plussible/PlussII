#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"South", "North", "North", "North"}))},
      {"amount", Shelf(pluss::make_series({50.0, 30.0, 20.0, 10.0}))},
  });
  std::cout << loans; std::cout << "\n";

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .std();
  std::cout << out; std::cout << "\n";
  return 0;
}
