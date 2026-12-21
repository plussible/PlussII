#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      6, 2, {0, 1, 2, 3, 4, 5}, {0, 0, 1, 1, 0, 1}, {1.0, 2.0, 1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {0.0, 0.0, 1.0, 1.0, 2.0, 2.0}, {6}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearMultiClassifier model;
  model.learn(x, y);

  const std::vector<double> history = model.loss_history();
  std::cout << "steps = " << history.size() << "\n";
  std::cout << "first loss = " << history.front() << "\n";
  std::cout << "last loss = " << history.back() << "\n";
  std::cout << "midpoint loss = " << history[history.size() / 2] << "\n";
  return 0;
}
