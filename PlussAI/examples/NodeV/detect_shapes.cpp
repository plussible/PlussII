// Object detection: where the objects are and what each one is. Pictures and boxes from folders, Ice's detector, Ice to
// train it, mean average precision to judge it, and the boxes drawn on a picture.
#include <pluss/ai/ice/insight.h>
#include <pluss/pluss.h>

#include <iostream>

#include "boxes_data.h"

namespace ice = pluss::ai::ice;
namespace insight = pluss::ai::insight;

int main() {
  pluss::rng_seed(7);
  boxed::write("boxes_data/train", 800, 1);  // your own: images/*.png and labels/*.txt in the YOLO layout
  boxed::write("boxes_data/valid", 100, 2);

  const auto mode = insight::ImageReadMode::Gray;
  const ice::insight::Augment augment{{ice::insight::hflip(), ice::insight::vflip(),
                                      ice::insight::jitter({.brightness = 0.2, .contrast = 0.2})}};
  const insight::DetectionFolder train("boxes_data/train", {.mode = mode, .transform = augment});
  const insight::DetectionFolder valid("boxes_data/valid", {.mode = mode});
  const auto classes = static_cast<std::int64_t>(train.classes().size());

  // Small, for small pictures. For photographs keep the defaults and call load_backbone with ImageNet's ResNet.
  ice::models::Detector detector({.classes = classes, .channels = 1, .width = 64, .head_layers = 2});

  detector.learn(train, valid,
                 {.batch_size = 16,
                  .learning_rate = 0.001,
                  .progress = {.verbose = true},
                  .execution = {.max_epochs = 8, .platform = ice::TrainPlatform::Auto}});

  const auto score = detector.evaluate(valid);
  std::cout << "mAP " << score.map << ", at overlap 0.5 " << score.map50 << ", at 0.75 " << score.map75 << "\n";

  // One picture: what is in it, and the same drawn on it.
  const auto picture = insight::read_input(valid.files().front(), {.mode = mode});
  const auto found = detector.detect(picture.unsqueeze(0), {.score = 0.4}).front();
  const auto labels = found.labels.items<std::int64_t>();
  const auto scores = found.scores.items<float>();
  std::vector<std::string> names;
  for (std::size_t i = 0; i < labels.size(); ++i) {
    names.push_back(train.classes()[labels[i]]);
    std::cout << names.back() << " with score " << scores[i] << "\n";
  }
  // Enlarged first, so that the names are readable.
  const auto bytes = insight::to_dtype(insight::resize(picture, {256, 256}, {.mode = pluss::ai::InterpolationMode::Nearest}),
                                      pluss::ScalarType::UInt8, true);
  insight::save("found.png", insight::draw::labelled_boxes(bytes, found.boxes * 4.0, names));
}
