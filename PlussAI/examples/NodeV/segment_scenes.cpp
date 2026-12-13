// Segmentation: give every pixel a class, then tell the individual objects apart. Pictures and masks from folders,
// Ice's U-Net, Ice to train it.
#include <pluss/ai/ice/insight.h>
#include <pluss/pluss.h>

#include <iostream>

#include "scenes_data.h"

namespace nn = pluss::nn;
namespace ice = pluss::ai::ice;
namespace insight = pluss::ai::insight;

int main() {
  pluss::rng_seed(7);
  scenes::write("scenes_data/train", 400, 1);  // your own: images/*.png and masks/*.png, a class number per pixel
  scenes::write("scenes_data/valid", 100, 2);

  const auto mode = insight::ImageReadMode::Gray;
  const ice::insight::Augment augment{{ice::insight::hflip(), ice::insight::vflip()}};
  const insight::SegmentationFolder train("scenes_data/train", {.mode = mode, .transform = augment});
  const insight::SegmentationFolder valid("scenes_data/valid", {.mode = mode});
  constexpr std::int64_t classes = 3;  // background, square, bar

  ice::models::UNet model({.classes = classes, .channels = 1, .width = 16, .depth = 2});

  const ice::TrainOptions options{.batch_size = 16,
                                  .learning_rate = 0.01,
                                  .loss = ice::LossKind::PixelDice,
                                  .progress = {.verbose = true},
                                  .loop_regularization = {.patience = 4, .restore_best_weights = true},
                                  .execution = {.max_epochs = 10, .platform = ice::TrainPlatform::Auto}};
  model.learn(train, valid, options);

  std::cout << "pixel accuracy " << model.assess(valid, options.loss).metric << "\n";
  std::cout << "mean IoU " << ice::insight::mean_iou(model, valid, classes) << "\n";

  // The classes of a few pictures, each written as a picture of its own (0, 120, 240), and the objects in them: every
  // set of touching pixels of a class is one.
  for (int i = 0; i < 4; ++i) {
    const auto mask = ice::insight::segment(model, valid.files()[i], {.mode = mode});
    insight::save("mask_" + std::to_string(i) + ".png", (mask * 120).to(pluss::ScalarType::UInt8).unsqueeze(0));
    for (std::int64_t kind = 1; kind < classes; ++kind) {
      const auto numbered = insight::ops::connected_components(mask.eq(kind));
      const auto found = numbered.max().item<std::int64_t>();
      std::cout << "picture " << i << ": " << found << (kind == 1 ? " square(s)" : " bar(s)") << "\n";
    }
  }
}
