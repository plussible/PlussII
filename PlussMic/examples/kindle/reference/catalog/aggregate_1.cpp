#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"mean_score", "score", pluss::table::DataFrame::SummaryOp::Mean}, {"total_visits", "visits", pluss::table::DataFrame::SummaryOp::Sum}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
