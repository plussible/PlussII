#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto this_mono = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  auto other_mono = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0}))},
  });

  auto pearson_out = this_mono.corr_with(other_mono, DataFrame::CorrMethod::Pearson);
  std::cout << pearson_out; std::cout << "\n";

  auto spearman_out = this_mono.corr_with(other_mono, DataFrame::CorrMethod::Spearman);
  std::cout << spearman_out; std::cout << "\n";
  return 0;
}
