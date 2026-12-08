// nn::save and nn::load: a reloaded model, BatchNorm statistics included, gives the same outputs; a file from another
// model raises. On the CPU and on each GPU.
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>

#include "gpu_places.h"

namespace {

namespace nn = pluss::nn;
using pluss::ScalarType;
using pluss::Series;

nn::Schedule make_model(std::int64_t channels) {
  return nn::Schedule(nn::Conv2d(1, channels, 3), nn::BatchNorm(channels), nn::ReLU(), nn::AdaptiveAvgPool2d(1),
                      nn::Flatten(), nn::Fusion(channels, 2));
}

bool raises(nn::Schedule model, const std::string& path) {
  try {
    nn::load(model, path);
  } catch (const pluss::Error&) {
    return true;
  }
  return false;
}

bool check(pluss::Platform platform, const std::string& name) {
  const std::string path = (std::filesystem::temp_directory_path() / ("pluss_model_file_" + name)).string();
  const Series x =
      pluss::series::arange(0, 128, 1).to(ScalarType::Float32).sin().reshape({2, 1, 8, 8}).to(platform);

  auto model = make_model(4);
  model->to(platform);
  model->forward(x * 3.0 + 1.0);  // moves the running statistics away from their start
  model->eval();
  nn::save(model, path);

  auto restored = make_model(4);
  restored->to(platform);
  nn::load(restored, path);
  restored->eval();
  const double gap = (model->forward(x) - restored->forward(x)).abs().max().item<float>();

  const nn::Schedule shallow(nn::Conv2d(1, 4, 3));
  const bool good = gap == 0.0 && raises(make_model(6), path) && raises(shallow, path) && raises(model, path + ".none");
  if (!good) std::cout << "model file check failed on " << name << ", output gap " << gap << "\n";
  std::filesystem::remove(path);
  return good;
}

}  // namespace

int main() {
  bool good = check(pluss::pCPU, "cpu");
  for (const auto& gpu : gpu_places::all()) good = check(gpu.platform, gpu.name) && good;
  std::cout << (good ? "saved models reload" : "FAILED") << std::endl;
  return good ? 0 : 1;
}
