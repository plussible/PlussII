#pragma once

// Writing down what is said: two convolutions and bidirectional LSTM layers over the log-mel spectrogram, trained with
// CTC (as in Deep Speech 2). A program that uses it links the audible library as well as pluss.

#include "pluss/ai/ice/model.h"
#include "pluss/ai/ice/models/audible/front_end.h"
#include "pluss/nn.h"

#include <pluss/ai/audible/datasets.h>
#include <pluss/ai/audible/text.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace pluss::ai::ice::models {

struct RecognizerOptions {
  ::pluss::ai::audible::Alphabet alphabet{};
  FrontEndOptions front{};
  std::int64_t hidden = 256;  // of each LSTM direction, and the channels of the convolutions
  std::int64_t layers = 3;    // LSTM layers
  double dropout = 0.1;       // between the LSTM layers
};

// Train it with learn() on an audible::SpeechFolder (TrainOptions::loss is not used: the recogniser has its own).
class SpeechRecognizer final : public Model {
public:
  explicit SpeechRecognizer(RecognizerOptions options = {});

  using Model::forward;
  using Model::compute_loss;
  // Clips [N, 1, samples] or [N, samples] to letter scores [N, frames, classes], one frame per two hops.
  [[nodiscard]] Series forward(const Series& x) const override;
  [[nodiscard]] Series compute_loss(const Series& predictions, const Batch& batch,
                                    const StepContext& ctx) const override;
  [[nodiscard]] StepResult test_step(const Batch& batch, const StepContext& ctx) const override;

  // What is said in each clip. `lengths` [N] gives each clip's own length in samples when they were padded.
  [[nodiscard]] std::vector<std::string> transcribe(const Series& clips, const Series& lengths = {}) const;

  struct Result {
    double char_errors = 0.0;
    double word_errors = 0.0;
  };
  // Error rates over a set.
  [[nodiscard]] Result evaluate(const ::pluss::ai::audible::SpeechFolder& data, std::int64_t batch_size = 8) const;

  [[nodiscard]] const RecognizerOptions& options() const noexcept { return options_; }

  struct Net;

private:
  // The number of score frames that clips of these lengths come to.
  [[nodiscard]] Series frames_of_(const Series& samples) const;

  RecognizerOptions options_;
  std::shared_ptr<pluss::nn::Module> net_;
};

}  // namespace pluss::ai::ice::models
