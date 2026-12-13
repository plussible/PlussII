// An image classifier from folders of pictures, with Ice: augment, train, save, reload and name a picture.
#include <pluss/ai/ice/insight.h>
#include <pluss/pluss.h>

#include <iostream>

#include "shapes_data.h"

namespace nn = pluss::nn;
namespace ice = pluss::ai::ice;
namespace insight = pluss::ai::insight;

ice::Outline make_model(std::int64_t classes) {
  return ice::Outline(nn::Conv2d(1, 16, 3, {.padding = 1}), nn::BatchNorm(16), nn::ReLU(), nn::MaxPool2d(2),
                      nn::Conv2d(16, 32, 3, {.padding = 1}), nn::BatchNorm(32), nn::ReLU(), nn::MaxPool2d(2),
                      nn::Conv2d(32, 32, 3, {.padding = 1}), nn::ReLU(),
                      nn::AdaptiveMaxPool2d(1), nn::Flatten(),
                      nn::Fusion(32, classes));
}

int main() {
  pluss::rng_seed(7);
  shapes::write("shapes_data/train", 600, 1);  // your own pictures go here, one subfolder per class
  shapes::write("shapes_data/valid", 150, 2);

  const auto mode = insight::ImageReadMode::Gray;
  const ice::insight::Augment augment{
      {ice::insight::hflip(), ice::insight::rotate(10), ice::insight::jitter({.brightness = 0.2, .contrast = 0.2})}};
  const insight::ImageFolder train("shapes_data/train", {.mode = mode, .transform = augment});
  const insight::ImageFolder valid("shapes_data/valid", {.mode = mode});
  const auto classes = static_cast<std::int64_t>(train.classes().size());

  const ice::TrainOptions options{.learning_rate = 0.01,
                                  .loss = ice::LossKind::CrossEntropy,
                                  .progress = {.verbose = true},
                                  .loop_regularization = {.patience = 3, .restore_best_weights = true},
                                  .execution = {.max_epochs = 8, .platform = ice::TrainPlatform::Auto}};

  auto model = make_model(classes);
  model.learn(train, valid, options);
  std::cout << "validation accuracy " << model.assess(valid, options.loss).metric << "\n";
  model.save("shapes.model");

  // Later, perhaps in another program: build the same model, load it, name a picture.
  auto restored = make_model(classes);
  restored.load("shapes.model");
  const std::string file = valid.files().front();
  std::cout << file << " is: " << ice::insight::classify(restored, file, train.classes(), {.mode = mode}) << "\n";
  std::cout << "reloaded model's accuracy " << restored.assess(valid, options.loss).metric << "\n";
}
