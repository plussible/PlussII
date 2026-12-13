// A digit classifier on MNIST (or Fashion-MNIST) with Ice. Run it with the folder that holds the unpacked files.
#include <pluss/ai/ice/insight.h>
#include <pluss/pluss.h>
#include <pluss/tils/datasets.h>

#include <iostream>

namespace nn = pluss::nn;
namespace ice = pluss::ai::ice;

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cout << "usage: " << argv[0] << " folder-with-the-mnist-files\n";
    return 1;
  }
  pluss::rng_seed(7);
  const auto train = pluss::datasets::mnist(argv[1], true);
  const auto test = pluss::datasets::mnist(argv[1], false);

  ice::Outline model(nn::Conv2d(1, 16, 3, {.padding = 1}), nn::BatchNorm(16), nn::ReLU(), nn::MaxPool2d(2),
                     nn::Conv2d(16, 32, 3, {.padding = 1}), nn::BatchNorm(32), nn::ReLU(), nn::MaxPool2d(2),
                     nn::Flatten(), nn::Fusion(32 * 7 * 7, 10));
  const ice::TrainOptions options{.batch_size = 128,
                                  .learning_rate = 0.003,
                                  .loss = ice::LossKind::CrossEntropy,
                                  .progress = {.verbose = true},
                                  .execution = {.max_epochs = 3, .platform = ice::TrainPlatform::Auto}};
  model.learn(train, test, options);
  std::cout << "test accuracy " << model.assess(test, options.loss).metric << "\n";
}
