#include "pluss/ai/ice/models/audible/classifier.h"

#include "pluss/ai/audible/augment/mask.h"

namespace pluss::ai::ice::models {

AudioClassifier::AudioClassifier(AudioClassifierOptions options)
    : options_(options), backbone_({.depth = options.depth, .classes = options.classes, .channels = 1}) {
  PLUSS_CHECK(options_.classes > 0 && options_.freq_mask >= 0 && options_.time_mask >= 0,
              "pluss::ai::ice::models::AudioClassifier: classes must be positive and the masks not negative");
  register_module(backbone_.module());
}

Series AudioClassifier::forward(const Series& x) const {
  PLUSS_CALL_GUARD();
  namespace audible = ::pluss::ai::audible;
  Series seen = front_end(x, options_.front);
  if (is_training()) {
    if (options_.freq_mask > 0) seen = audible::mask_frequency(seen, {.max_width = options_.freq_mask, .each = true});
    if (options_.time_mask > 0) seen = audible::mask_time(seen, {.max_width = options_.time_mask, .each = true});
  }
  return backbone_.forward(seen.unsqueeze(1));
}

}  // namespace pluss::ai::ice::models
