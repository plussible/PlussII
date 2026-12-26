#pragma once

#include <pluss/nn.h>
#include <pluss/pluss.h>

#include "04_deep_learning/data/matrix.h"

namespace dl::nn {

// A feed-forward regressor: in -> 32 -> 16 -> 1 with ReLU between.
struct HousingMlpImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second, last;

  HousingMlpImpl(const pluss::Config& cfg, std::int64_t inputs)
      : Module(true), first(inputs, 32, true, cfg, 11ULL), second(32, 16, true, cfg, 12ULL), last(16, 1, true, cfg, 13ULL) {
    module_record("first", first);
    module_record("second", second);
    module_record("last", last);
  }

  pluss::Series forward(const pluss::Series& x) const {
    return last->forward(second->forward(first->forward(x).relu()).relu());
  }
};

PLUSS_MODULE(HousingMlp);

// Full-batch Adam; returns the loss after each epoch.
std::vector<double> fit(HousingMlp& model, const data::Matrix& data, int epochs, double learning_rate);

double mse(HousingMlp& model, const data::Matrix& data);

}  // namespace dl::nn
