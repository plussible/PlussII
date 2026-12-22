#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto monthly = DataFrame({
      {"jan_sales", Shelf(pluss::make_series({100.0, 200.0}))},
      {"feb_sales", Shelf(pluss::make_series({150.0, 250.0}))},
  });
  auto stacked = monthly.stack();
  DataFrame::ResetLabelOptions options;
  options.names = {"case", "feature"};
  auto plain = stacked.labels().reset(options);
  std::cout << plain; std::cout << "\n";
  return 0;
}
