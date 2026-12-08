// The norm and transposed-convolution modules in use, on the CPU and on MPS: running statistics, train and eval, and a
// small encoder and decoder that learns to rebuild its input. Values against torch are in NodeK/parity.
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <string>

#include "gpu_places.h"

namespace {

namespace nn = pluss::nn;
using pluss::ScalarType;
using pluss::Series;

int failures = 0;
void expect(bool ok, const std::string& what) {
  std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
  failures += ok ? 0 : 1;
}

double value(const Series& x) { return x.to(pluss::pCPU).item<float>(); }

void run_on(pluss::Platform platform, const std::string& name) {
  const pluss::Config config = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(platform);
  // Two channels, four values each: means 2.5 and 25, unbiased variances 5/3 and 500/3.
  const Series x = pluss::make_series(std::vector<double>{1, 2, 3, 4, 10, 20, 30, 40}, {1, 2, 4})
                       .to(ScalarType::Float32)
                       .to(platform);

  nn::BatchNorm batch(nn::BatchNormOptions{.channels = 2, .cfg = config});
  const Series trained = batch->forward(x);
  expect(std::abs(value(trained.mean())) < 1e-5, name + ": a training batch comes out centred");
  const Series mean = batch->running_mean().to(pluss::pCPU);
  const Series variance = batch->running_var().to(pluss::pCPU);
  expect(std::abs(mean.select(0, 0).item<float>() - 0.25f) < 1e-6 && std::abs(mean.select(0, 1).item<float>() - 2.5f) < 1e-5,
         name + ": running_mean moves a tenth of the way to the batch mean");
  expect(std::abs(variance.select(0, 0).item<float>() - (0.9f + 0.5f / 3)) < 1e-6,
         name + ": running_var moves towards the unbiased variance");
  batch->eval();
  const Series first = batch->forward(x);
  const Series second = batch->forward(x);
  expect(value((first - second).abs().max()) == 0.0 &&
             value((batch->running_mean() - mean.to(platform)).abs().max()) == 0.0,
         name + ": eval uses the running values and leaves them alone");
  expect(batch->parameters().size() == 2 && batch->buffers().size() == 2, name + ": two parameters and two buffers");

  const Series images = pluss::series::rand({2, 4, 5, 5}).to(ScalarType::Float32).to(platform);
  nn::GroupNorm group(nn::GroupNormOptions{.groups = 2, .channels = 4, .cfg = config});
  expect(std::abs(value(group->forward(images).mean())) < 1e-5, name + ": GroupNorm");
  nn::InstanceNorm instance(nn::InstanceNormOptions{.channels = 4, .cfg = config});
  expect(instance->parameters().empty() && std::abs(value(instance->forward(images).mean(std::vector<std::int64_t>{2, 3}, false).abs().max())) < 1e-5,
         name + ": InstanceNorm centres every channel of every sample");

  // Halve the size with a convolution, double it back with a transposed one.
  nn::Conv2d down(nn::Conv2dOptions{.in_channels = 1, .out_channels = 8, .kernel_size = {4, 4}, .stride = {2, 2},
                                    .padding = {1, 1}, .cfg = config, .seed = 1});
  nn::BatchNorm middle(nn::BatchNormOptions{.channels = 8, .cfg = config});
  nn::ConvTranspose2d up(nn::ConvTranspose2dOptions{.in_channels = 8, .out_channels = 1, .kernel_size = {4, 4},
                                                    .stride = {2, 2}, .padding = {1, 1}, .cfg = config, .seed = 3});
  auto parameters = down->parameters();
  for (const auto& p : middle->parameters()) parameters.push_back(p);
  for (const auto& p : up->parameters()) parameters.push_back(p);
  nn::optim::AdamOptions adam;
  adam.learning_rate = 0.02;
  nn::optim::Adam optimizer(parameters, adam);

  Series pictures = pluss::series::zeros({8, 1, 12, 12}, config);
  for (std::int64_t i = 0; i < 8; ++i) pictures.slice(0, i, i + 1).slice(2, i, i + 4).fill_(1.0);
  double before = 0.0;
  double after = 0.0;
  for (int step = 0; step < 150; ++step) {
    const Series rebuilt = up->forward(middle->forward(down->forward(pictures)).relu());
    if (step == 0) expect(rebuilt.sizes() == pictures.sizes(), name + ": the decoder returns the input's size");
    const Series loss = (rebuilt - pictures).square().mean();
    optimizer.clear();
    loss.reverse();
    optimizer.step();
    after = value(loss);
    if (step == 0) before = after;
  }
  std::cout << name << " reconstruction loss " << before << " -> " << after << "\n";
  expect(after < 0.2 * before, name + ": the encoder and decoder learn");
}

}  // namespace

int main() {
  run_on(pluss::pCPU, "cpu");
  for (const auto& gpu : gpu_places::all()) run_on(gpu.platform, gpu.name);
  std::cout << (failures == 0 ? "all passed" : "FAILURES: " + std::to_string(failures)) << "\n";
  return failures == 0 ? 0 : 1;
}
