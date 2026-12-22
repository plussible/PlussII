#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto monthly = DataFrame({
      {"jan_sales", Shelf(pluss::make_series({100.0, 200.0}))},
      {"feb_sales", Shelf(pluss::make_series({150.0, 250.0}))},
  });
  std::cout << monthly; std::cout << "\n";
  auto stacked = monthly.stack();
  std::cout << stacked.labels().names().size() << "\n";  // case-label levels: "case", "feature"
  std::cout << stacked.features().size() << "\n";        // remaining ordinary feature: "value"
  return 0;
}
