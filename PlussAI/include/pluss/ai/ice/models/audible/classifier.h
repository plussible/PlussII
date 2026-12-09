#pragma once

// Naming a sound: a ResNet over the log-mel spectrogram. A program that uses it links the audible library as well as
// pluss.

#include "pluss/ai/ice/model.h"
#include "pluss/ai/ice/models/audible/front_end.h"
#include "pluss/ai/ice/models/vision/resnet.h"

#include <cstdint>

namespace pluss::ai::ice::models {

struct AudioClassifierOptions {
  std::int64_t classes = 2;
  FrontEndOptions front{};
  int depth = 18;  // of the ResNet
  // While training, a random band of up to this many mel bins and a stretch of up to this many frames are blanked
  // (SpecAugment). 0: none.
  std::int64_t freq_mask = 0;
  std::int64_t time_mask = 0;
};

// Train it with learn() on an audible::AudioFolder, or on waveforms [N, 1, samples] and class numbers [N].
class AudioClassifier final : public Model {
public:
  explicit AudioClassifier(AudioClassifierOptions options = {});

  using Model::forward;
  // Clips [N, 1, samples] or [N, samples] to scores [N, classes].
  [[nodiscard]] Series forward(const Series& x) const override;

  [[nodiscard]] const AudioClassifierOptions& options() const noexcept { return options_; }

private:
  AudioClassifierOptions options_;
  ResNet backbone_;
};

}  // namespace pluss::ai::ice::models
