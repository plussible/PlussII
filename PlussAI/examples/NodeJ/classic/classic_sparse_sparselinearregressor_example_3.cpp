#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor model;
  cls::LinearFamilyOptions robust{};
  robust.objective = cls::LinearObjective::RobustLeast;
  robust.robust_transition = 1.0;
  const cls::Status refused = model.learn(x, y, {}, robust);
  std::cout << "RobustLeast ok = " << std::boolalpha << refused.ok() << "\n";
  std::cout << "message = " << refused.message << "\n";

  return 0;
}
