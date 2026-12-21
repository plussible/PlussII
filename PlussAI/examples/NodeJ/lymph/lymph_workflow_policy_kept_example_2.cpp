#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <limits>

// A workflow whose policy rejects rows predicts for fewer rows than the frame
// has; kept() says which ones, so each prediction can be put back beside its row.
int main() {
  namespace lymph = pluss::ai::lymph;
  namespace workflow = lymph::workflow;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const double nan_val = std::numeric_limits<double>::quiet_NaN();
  const DataFrame train({
      {"a", Shelf(pluss::make_series({0.1, 0.2, 0.3, 0.4, 0.6, 0.7, 0.8, 0.9}, {8}, f64))},
      {"y", Shelf(pluss::make_series({0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0}, {8}, f64))},
  });
  const DataFrame fresh({
      {"a", Shelf(pluss::make_series({0.15, nan_val, 0.85, 0.65}, {4}, f64))},
  });

  workflow::Policy policy{};
  policy.reject({"a"});
  workflow::Workflow flow = workflow::make(lymph::models::logistic_regression(), policy);
  flow.learn_(train, lymph::DataFrameBatchOptions{.label_feature = "y"});

  const pluss::Series predicted = flow.infer(fresh);
  const pluss::Series rows = policy.kept(fresh);
  std::cout << "predictions = " << predicted << "\n";
  std::cout << "belong to rows = " << rows << "\n";
  return 0;
}
