#include "pluss/ai/ice/models/audible/recognizer.h"

#include <algorithm>

namespace pluss::ai::ice::models {
namespace {

namespace nn = ::pluss::nn;
namespace audible = ::pluss::ai::audible;

// The convolutions look this many spectrogram frames at once; the first one halves the frame rate.
constexpr std::int64_t kKernel = 11;
constexpr std::int64_t kStride = 2;

}  // namespace

struct SpeechRecognizer::Net final : nn::Module {
  explicit Net(const RecognizerOptions& o)
      : Module(true),
        first(o.front.n_mels, o.hidden, kKernel, kStride, kKernel / 2),
        second(o.hidden, o.hidden, kKernel, 1, kKernel / 2),
        first_norm(o.hidden),
        second_norm(o.hidden),
        memory(o.hidden, o.hidden, o.layers, true, true, o.layers > 1 ? o.dropout : 0.0, true),
        letters(2 * o.hidden, o.alphabet.classes()) {
    module_record("conv1", first);
    module_record("bn1", first_norm);
    module_record("conv2", second);
    module_record("bn2", second_norm);
    module_record("lstm", memory);
    module_record("out", letters);
  }

  nn::Conv1d first, second;
  nn::BatchNorm first_norm, second_norm;
  nn::LSTM memory;
  nn::Fusion letters;
};

SpeechRecognizer::SpeechRecognizer(RecognizerOptions options) : options_(std::move(options)) {
  PLUSS_CHECK(options_.hidden > 0 && options_.layers > 0,
              "pluss::ai::ice::models::SpeechRecognizer: hidden and layers must be positive");
  net_ = std::make_shared<Net>(options_);
  register_module(*net_);
}

Series SpeechRecognizer::forward(const Series& x) const {
  PLUSS_CALL_GUARD();
  const auto& net = static_cast<const Net&>(*net_);
  Series out = front_end(x, options_.front);  // [N, mels, frames]
  out = net.first_norm->forward(net.first->forward(out)).relu();
  out = net.second_norm->forward(net.second->forward(out)).relu();
  out = std::get<0>(net.memory->forward(out.transpose(1, 2)));
  return net.letters->forward(out);
}

Series SpeechRecognizer::frames_of_(const Series& samples) const {
  // 1 + samples / hop spectrogram frames, then halved, rounding up
  const Series spectrogram = samples.to(ScalarType::Int64).floor_divide(options_.front.hop_length) + 1;
  return (spectrogram + (kStride - 1)).floor_divide(kStride);
}

Series SpeechRecognizer::compute_loss(const Series& predictions, const Batch& batch, const StepContext& ctx) const {
  PLUSS_CALL_GUARD();
  PLUSS_CHECK(batch.has_targets() && batch.has(batch_field_names::extra(2)) && batch.has(batch_field_names::extra(3)),
              "pluss::ai::ice::models::SpeechRecognizer: a batch needs clips, letters, clip lengths and letter "
              "counts, as an audible::SpeechFolder gives them");
  const auto platform = predictions.platform();
  const Series heard = frames_of_(batch.field(batch_field_names::extra(2))).to(platform);
  const Series loss = nn::losses::CTC(predictions.log_softmax(2).transpose(0, 1), batch.targets().to(platform), heard,
                                      batch.field(batch_field_names::extra(3)).to(platform),
                                      {.zero_infinity = true});
  return apply_objective_regularization_(loss, ctx);
}

StepResult SpeechRecognizer::test_step(const Batch&, const StepContext&) const {
  PLUSS_FAIL("pluss::ai::ice::models::SpeechRecognizer: use evaluate(data), which gives the error rates");
}

std::vector<std::string> SpeechRecognizer::transcribe(const Series& clips, const Series& lengths) const {
  PLUSS_CALL_GUARD();
  const ::pluss::DisableGrad no_grad;
  const Series scores = infer(clips);
  const Series counted = lengths.defined() ? frames_of_(lengths) : Series{};
  std::vector<std::string> out;
  for (const auto& classes : audible::ctc_decode(scores, counted)) out.push_back(options_.alphabet.decode(classes));
  return out;
}

SpeechRecognizer::Result SpeechRecognizer::evaluate(const audible::SpeechFolder& data, std::int64_t batch_size) const {
  PLUSS_CALL_GUARD();
  PLUSS_CHECK(batch_size > 0, "pluss::ai::ice::models::SpeechRecognizer::evaluate: batch_size must be positive");
  std::vector<std::string> heard, truth;
  for (std::int64_t from = 0; from < data.size(); from += batch_size) {
    std::vector<Series> clips, lengths;
    for (std::int64_t i = from; i < std::min(from + batch_size, data.size()); ++i) {
      const auto sample = data.get(i);
      clips.push_back(sample.at(0));
      lengths.push_back(sample.at(2));
      truth.push_back(data.texts()[static_cast<std::size_t>(i)]);
    }
    const auto said = transcribe(pluss::series::unite(clips, 0), pluss::series::unite(lengths, 0));
    heard.insert(heard.end(), said.begin(), said.end());
  }
  return {audible::char_errors(heard, truth), audible::word_errors(heard, truth)};
}

}  // namespace pluss::ai::ice::models
