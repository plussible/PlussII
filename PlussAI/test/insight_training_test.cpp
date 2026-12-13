// A whole image-classification run: PNG files on disk, read by a DataLoader as batches are made, a small CNN, training
// and testing, on the CPU and on each GPU. The pictures are a horizontal bar, a vertical bar or a square, anywhere in a noisy
// 24x24 frame.
#include <pluss/ai/insight.h>
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>

#include "../examples/NodeV/shapes_data.h"
#include "gpu_places.h"

namespace {

namespace nn = pluss::nn;
namespace insight = pluss::ai::insight;
using pluss::ScalarType;
using pluss::Series;

bool train_on(pluss::Platform platform, const std::string& name, const insight::ImageFolder& train,
              const insight::ImageFolder& test) {
  pluss::loader::DataLoader batches(train, {.batch_size = 32, .shuffle = true, .seed = 7, .target_platform = platform});
  pluss::loader::DataLoader held_out(test, {.batch_size = 64, .target_platform = platform});

  // Built on the CPU and then moved, as a user does it.
  const auto convolution = [](std::int64_t in, std::int64_t out, std::int64_t stride, std::uint64_t seed) {
    return nn::Conv2d(nn::Conv2dOptions{.in_channels = in, .out_channels = out, .kernel_size = {5, 5},
                                        .stride = {stride, stride}, .seed = seed, .same = true});
  };
  const pluss::Config config = pluss::Config{}.with_dtype(ScalarType::Float32);
  nn::Schedule model(convolution(1, 8, 1, 1), nn::ReLU(), convolution(8, 16, 2, 3), nn::ReLU(),
                     nn::AdaptiveMaxPool2d(1), nn::Flatten(), nn::Fusion(16, 3, true, config, 5ULL));
  model->to(platform);
  nn::optim::Adam optimizer(model->parameters(), {.learning_rate = 0.02});

  const double before = nn::accuracy(model, held_out);
  const auto start = std::chrono::steady_clock::now();
  for (int epoch = 1; epoch <= 8; ++epoch) {
    double total = 0;
    for (const auto& batch : batches) {
      const Series loss = nn::losses::CrossEntropy(model->forward(batch.x()), batch.y());
      optimizer.clear();
      loss.reverse();
      optimizer.step();
      total += loss.item<float>();
    }
    std::cout << name << " epoch " << epoch << " loss " << total / static_cast<double>(batches.batch_count()) << "\n";
  }
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  const double after = nn::accuracy(model, held_out);
  std::cout << name << " test accuracy " << before << " before, " << after << " after, " << seconds << " s\n";
  return after > 0.95;
}

}  // namespace

int main() {
  const auto folder = std::filesystem::temp_directory_path() / "pluss_insight_training";
  std::filesystem::remove_all(folder);
  shapes::write(folder / "train", 600, 1);
  shapes::write(folder / "test", 150, 2);
  const insight::ImageFolderOptions gray{.mode = insight::ImageReadMode::Gray};
  const insight::ImageFolder train((folder / "train").string(), gray);
  const insight::ImageFolder test((folder / "test").string(), gray);
  bool good = train_on(pluss::pCPU, "cpu", train, test);
  for (const auto& gpu : gpu_places::all()) good = train_on(gpu.platform, gpu.name, train, test) && good;
  std::filesystem::remove_all(folder);
  return good ? 0 : 1;
}
