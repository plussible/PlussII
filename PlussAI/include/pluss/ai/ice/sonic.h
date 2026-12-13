#pragma once

// Ice for sound: naming a sound file with a trained model, and the audio models. A program that includes it links the
// sonic library as well as pluss.

#include "pluss/ai/ice.h"
#include "pluss/ai/ice/models/sonic/classifier.h"
#include "pluss/ai/ice/models/sonic/recognizer.h"

#include <pluss/ai/sonic.h>
#include <pluss/detail/result_read.h>

#include <string>
#include <vector>

namespace pluss::ai::ice::sonic {

// The class name a trained model gives a sound file. `options` must read it as the training clips were read.
inline std::string classify(const Model& model, const std::string& file, const std::vector<std::string>& classes,
                            const ::pluss::ai::sonic::AudioFolderOptions& options = {}) {
  const Series scores = model.infer(::pluss::ai::sonic::read_input(file, options).unsqueeze(0));
  const ::pluss::detail::ResultRead reading;  // the answer is a name
  const auto best = static_cast<std::size_t>(scores.argmax().to(pluss::pCPU).item<std::int64_t>());
  PLUSS_CHECK(best < classes.size(), "ice::sonic::classify: the model has more classes than there are names");
  return classes[best];
}

// What a trained recogniser hears in a sound file.
inline std::string transcribe(const models::SpeechRecognizer& model, const std::string& file) {
  const Series clip = ::pluss::ai::sonic::read_input(file, {.sample_rate = model.options().front.sample_rate});
  return model.transcribe(clip.unsqueeze(0)).front();
}

}  // namespace pluss::ai::ice::sonic
