#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "North", "South"}))},
      {"amount", Shelf(pluss::make_series({10.0, 20.0, 30.0, 50.0}))},
  });
  std::cout << loans; std::cout << "\n";

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .std();
  std::cout << out; std::cout << "\n";
  return 0;
}
