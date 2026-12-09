// A speech recogniser from recordings and their transcripts, with Ice. The made-up language here has four letters, each
// a tone, so that it trains in minutes; with real speech you need far more recordings and a larger model.
#include <pluss/ai/ice/audible.h>
#include <pluss/pluss.h>

#include <iostream>

#include "sound_data.h"

namespace ice = pluss::ai::ice;
namespace audible = pluss::ai::audible;

int main() {
  pluss::rng_seed(7);
  sounds::write_words("sound_words/train", 200, 1);  // your own: 7.wav goes with 7.txt
  sounds::write_words("sound_words/valid", 40, 2);

  const audible::SpeechFolderOptions reading{.sample_rate = sounds::kRate, .alphabet = audible::Alphabet("abcd")};
  const audible::SpeechFolder train("sound_words/train", reading);
  const audible::SpeechFolder valid("sound_words/valid", reading);

  ice::models::SpeechRecognizer model(
      {.alphabet = reading.alphabet,
       .front = {.sample_rate = sounds::kRate, .n_fft = 256, .hop_length = 128, .n_mels = 32},
       .hidden = 64,
       .layers = 2});
  const ice::TrainOptions options{.batch_size = 16,
                                  .learning_rate = 3e-3,
                                  .progress = {.verbose = true},
                                  .execution = {.max_epochs = 20, .platform = ice::TrainPlatform::Auto}};
  model.learn(train, valid, options);

  const auto result = model.evaluate(valid);
  std::cout << "letters wrong " << result.char_errors << ", words wrong " << result.word_errors << "\n";
  const std::string file = valid.files().front();
  std::cout << file << " says \"" << ice::audible::transcribe(model, file) << "\", truth \"" << valid.texts().front()
            << "\"\n";
}
