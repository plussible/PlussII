#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier with_intercept;
  with_intercept.learn(x, y);

  cls::LinearFamilyOptions no_intercept = cls::sparse_logistic_options();
  no_intercept.fit_intercept = false;
  cls::SparseLinearBinaryClassifier without_intercept;
  without_intercept.learn(x, y, {}, no_intercept);

  const double diff = (with_intercept.infer_scores(x).value() - without_intercept.infer_scores(x).value())
                           .abs().amax(0, false).item<double>();
  std::cout << "max abs diff (fit_intercept = false) = " << diff << "\n";

  return 0;
}
