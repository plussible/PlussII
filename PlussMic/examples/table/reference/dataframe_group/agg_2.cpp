#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
      {"status", Shelf(pluss::make_note({"good", "good", "bad", "good"}))},
  });
  auto out = loans.group()
                  .by({"region"})
                  .agg({
                      {"", "amount", DataFrame::GroupOp::Min},
                      {"", "amount", DataFrame::GroupOp::Max},
                  });
  std::cout << out; std::cout << "\n";
  return 0;
}
