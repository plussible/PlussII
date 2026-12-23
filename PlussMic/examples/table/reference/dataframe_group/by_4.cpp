#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto indexed = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"year", Shelf(pluss::make_series({2023.0, 2024.0, 2023.0, 2024.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
  }).labels().set({"region", "year"});
  DataFrame bad;
  try {
    auto out = bad.group()
                      .by(DataFrame::LabelGroup{.label = "region"})
                      .agg({
                          {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                      });
  } catch (const pluss::Error& e) {
    std::cout << "by: " << e.message() << "\n";
  }
  return 0;
}
