#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>

int main() {
  namespace lymph = pluss::ai::lymph;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const pluss::Config f64 =
      pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const pluss::Series income = pluss::make_series(
      {1.0, 1.4, 1.8, 2.2, 2.6, 3.0, 2.4, 1.6, 2.0, 2.8,
       3.2, 3.6, 4.0, 4.4, 4.8, 3.4, 5.0, 3.8, 4.2, 3.0}, {20}, f64);
  const pluss::Series balance = pluss::make_series(
      {0.6, 1.0, 1.3, 1.6, 1.9, 2.2, 2.6, 2.0, 0.8, 1.4,
       2.4, 2.8, 3.1, 3.4, 3.7, 1.8, 4.0, 3.6, 2.2, 3.2}, {20}, f64);
  const pluss::Series y = pluss::make_series(
      {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {20}, f64);
  const DataFrame x({{"income", Shelf(income)}, {"balance", Shelf(balance)}});

  lymph::models::Builder builder = lymph::models::build({
      {"logreg", lymph::models::logistic_regression()},
      {"tree", lymph::models::tree::decision_tree_classifier({.max_depth = 2})},
  });

  lymph::options::CrossVal cv{};
  cv.folds = 3;
  (void)builder.benchmark(x, y, cv);
  std::cout << "after benchmark:  benchmarked = " << std::boolalpha << builder.benchmarked() << "\n";

  // The remembered result describes the models that were benchmarked. Changing
  // the registry -- inject, eject, or reaching a model through a non-const
  // get() -- discards it, so best() can never return a model the builder no
  // longer holds.
  builder.inject("knn", lymph::models::knn_classifier());
  std::cout << "after inject:     benchmarked = " << builder.benchmarked() << "\n";
  try {
    (void)builder.best();
  } catch (const pluss::Error& e) {
    std::cout << "best(): " << e.message() << "\n";
  }

  (void)builder.benchmark(x, y, cv);
  (void)builder.eject("knn");
  std::cout << "after eject:      benchmarked = " << builder.benchmarked() << "\n";

  return 0;
}
