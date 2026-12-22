#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });
  DataFrame bad;
  try {
    bad.aggregate({
        {"total_amount", "amount", DataFrame::SummaryOp::Sum},
    }, true);
  } catch (const pluss::Error& e) {
    std::cout << "aggregate: " << e.message() << "\n";
  }
  return 0;
}
