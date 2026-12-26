#include "04_deep_learning/nn/mlp.h"

namespace dl::nn {

using pluss::Series;

std::vector<double> fit(HousingMlp& model, const data::Matrix& data, int epochs, double learning_rate) {
  model->train(true);
  pluss::nn::optim::AdamOptions options{};
  options.learning_rate = learning_rate;
  pluss::nn::optim::Adam optimizer(model->parameters(), options);
  std::vector<double> history;
  for (int epoch = 0; epoch < epochs; ++epoch) {
    const Series loss = (model->forward(data.x) - data.y).square().mean();
    optimizer.clear();
    loss.reverse();
    optimizer.step();
    history.push_back(loss.to(pluss::pCPU, pluss::ScalarType::Float64).item<double>());
  }
  return history;
}

double mse(HousingMlp& model, const data::Matrix& data) {
  model->train(false);
  return (model->forward(data.x) - data.y).square().mean().to(pluss::pCPU, pluss::ScalarType::Float64).item<double>();
}

}  // namespace dl::nn
