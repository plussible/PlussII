// Trains the forest and saves it under models/.   pluss run src/apps/train_forest.cpp
#include <iostream>

#include "03_ml_classic/models/workflows.h"

int main() {
  namespace lymph = pluss::ai::lymph;
  const auto frame = pluss::table::DataFrame::load_csv("../data/market/housing.csv");
  auto wf = housing_ml::models::make(lymph::models::random_forest_regressor({.learners = 40, .subsample = 0.85}));
  wf.learn_(housing_ml::data::payload(frame));
  const auto path = housing_ml::models::bundle_path("models", "forest");
  wf.save(path);
  std::cout << "saved " << path << ", in-sample R2 " << wf.assess(housing_ml::data::payload(frame)).r2.item<double>() << "\n";
}
