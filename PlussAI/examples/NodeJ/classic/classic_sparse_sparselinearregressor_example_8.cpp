#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      6, 2, {0, 1, 2, 3, 4, 5}, {0, 0, 1, 1, 0, 1}, {1.0, 2.0, 1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 2.0, 3.0, 4.0, 5.0, 6.0}, {6}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor model;
  model.learn(x, y);

  const std::vector<double> history = model.loss_history();
  std::cout << "entries = " << history.size() << "\n";
  std::cout << "loss = " << history.front() << "\n";
  return 0;
}
