// A model that has been moved, converted or restored must still learn: gradients must reach its parameters. On the CPU and on each GPU.
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include <iostream>
#include <string>

#include "gpu_places.h"

namespace {

namespace nn = pluss::nn;
using pluss::ScalarType;
using pluss::Series;

// Whether one backward pass gives every parameter a gradient that is not all zero.
bool learns(nn::Schedule& model, const Series& x, const std::string& what) {
  for (const auto& parameter : model->parameters()) parameter->clear();
  model->forward(x).pow(2.0).sum().reverse();
  for (const auto& parameter : model->parameters()) {
    const bool good =
        parameter->sensitivity().defined() && parameter->sensitivity().abs().max().item<float>() > 0.0f;
    if (!good) {
      std::cout << "no gradient reaches the parameters " << what << "\n";
      return false;
    }
  }
  return true;
}

bool check(pluss::Platform platform, const std::string& name) {
  nn::Schedule model(nn::Fusion(4, 8), nn::Tanh(), nn::Fusion(8, 2));
  const Series x = pluss::series::arange(0, 12, 1).to(ScalarType::Float32).sin().reshape({3, 4}).to(platform);
  model->to(platform);
  bool good = learns(model, x, "after to(" + name + ")");
  model->to(platform);  // already there
  good = learns(model, x, "after a second to(" + name + ")") && good;
  const auto snapshot = model->snapshot();
  model->restore(snapshot);
  good = learns(model, x, "after restore() on " + name) && good;
  if (platform != pluss::pMPS) {  // Metal has no Float64
    model->to(ScalarType::Float64);
    good = learns(model, x.to(ScalarType::Float64), "after to(Float64) on " + name) && good;
  }
  return good;
}

// In training, a layer's dropout must change from one step to the next; in evaluation it must be off.
bool drops_anew() {
  const Series x = pluss::series::arange(0, 64, 1).to(ScalarType::Float32).sin().reshape({4, 2, 8});
  nn::TransformerEncoderLayer layer(nn::TransformerEncoderLayerOptions{.d_model = 8, .nhead = 2, .dim_feedforward = 16, .dropout = 0.5});
  nn::LSTM lstm(nn::LSTMOptions{.input_size = 8, .hidden_size = 8, .num_layers = 3, .dropout = 0.5});
  const auto differs = [](const Series& a, const Series& b) { return (a - b).abs().max().item<float>() > 0.0f; };
  const bool changes = differs(layer->forward(x), layer->forward(x)) &&
                       differs(std::get<0>(lstm->forward(x)), std::get<0>(lstm->forward(x)));
  layer->eval();
  lstm->eval();
  const bool steady = !differs(layer->forward(x), layer->forward(x)) &&
                      !differs(std::get<0>(lstm->forward(x)), std::get<0>(lstm->forward(x)));
  if (!changes || !steady) std::cout << "dropout masks: changes in training " << changes << ", off in eval " << steady << "\n";
  return changes && steady;
}

}  // namespace

int main() {
  bool good = check(pluss::pCPU, "cpu");
  good = drops_anew() && good;
  for (const auto& gpu : gpu_places::all()) good = check(gpu.platform, gpu.name) && good;
  std::cout << (good ? "every parameter learns" : "FAILED") << std::endl;
  return good ? 0 : 1;
}
