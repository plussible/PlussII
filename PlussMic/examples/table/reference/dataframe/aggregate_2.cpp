#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });
  auto summary = orders.aggregate({
      {"", "amount", DataFrame::SummaryOp::Max},
  });
  std::cout << summary; std::cout << "\n";
  return 0;
}
