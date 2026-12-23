#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"region", Shelf(pluss::make_note({"South", "South", "North", "North"}))},
      {"amount", Shelf(pluss::make_series({120.0, 80.0, 250.0, 100.0}))},
  });

  auto totals = sales.group()
                    .by({"region"})
                    .agg({
                        {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                    });

  auto keep = totals.features("amount_sum").gt(200.0);
  auto out = sales.group().by({"region"}).filter(keep);
  std::cout << out; std::cout << "\n";
  return 0;
}
