#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier model;
  cls::LinearFamilyOptions wrong_objective{};
  wrong_objective.objective = cls::LinearObjective::LeastSquares;
  const cls::Status refused = model.learn(x, y, {}, wrong_objective);
  std::cout << "LeastSquares ok = " << std::boolalpha << refused.ok() << "\n";
  std::cout << "message = " << refused.message << "\n";

  cls::LinearFamilyOptions hinge = cls::sparse_logistic_options();
  hinge.objective = cls::LinearObjective::Hinge;
  const cls::Status hinge_status = model.learn(x, y, {}, hinge);
  std::cout << "Hinge ok = " << hinge_status.ok() << "\n";

  return 0;
}
