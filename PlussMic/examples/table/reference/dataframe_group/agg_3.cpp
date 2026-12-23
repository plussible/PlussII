#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto indexed = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"year", Shelf(pluss::make_series({2023.0, 2024.0, 2023.0, 2024.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
  }).labels().set({"region", "year"});

  auto out = indexed.group()
                    .by(DataFrame::LabelGroup{.names = {"region", "year"}})
                    .agg({
                        {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                    });
  std::cout << out; std::cout << "\n";
  return 0;
}
