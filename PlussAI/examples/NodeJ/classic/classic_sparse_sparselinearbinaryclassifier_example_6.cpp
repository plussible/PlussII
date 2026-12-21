#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      3, 1, {0, 1, 2}, {0, 0, 0}, {1.0, 2.0, 3.0}).value();
  const pluss::Series two_class = pluss::make_series(
      {0.0, 5.0, 5.0}, {3}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier model;
  const cls::Status learned = model.learn(x, two_class);
  std::cout << "learn ok = " << std::boolalpha << learned.ok() << "\n";
  // Predictions carry the label values that were learned, here 0 and 5.
  std::cout << "infer = " << model.infer(x).value() << "\n";

  const pluss::Series three_class = pluss::make_series(
      {0.0, 1.0, 5.0}, {3}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));
  const cls::Status refused = model.learn(x, three_class);
  std::cout << "three labels ok = " << refused.ok() << "\n";
  std::cout << "message = " << refused.message << "\n";

  return 0;
}
