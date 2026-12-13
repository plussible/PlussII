// A sound classifier from folders of recordings, with Ice: train, save, reload and name a file.
#include <pluss/ai/ice/sonic.h>
#include <pluss/pluss.h>

#include <iostream>

#include "sound_data.h"

namespace ice = pluss::ai::ice;
namespace sonic = pluss::ai::sonic;

int main() {
  pluss::rng_seed(7);
  sounds::write_kinds("sound_kinds/train", 40, 1);  // your own recordings go here, one subfolder per class
  sounds::write_kinds("sound_kinds/valid", 10, 2);

  const sonic::AudioFolder train("sound_kinds/train");
  const sonic::AudioFolder valid("sound_kinds/valid");
  const ice::models::AudioClassifierOptions shape{
      .classes = static_cast<std::int64_t>(train.classes().size()),
      .front = {.sample_rate = sounds::kRate, .n_fft = 256, .hop_length = 128, .n_mels = 32},
      .freq_mask = 4,
      .time_mask = 6};

  const ice::TrainOptions options{.batch_size = 16,
                                  .learning_rate = 1e-3,
                                  .loss = ice::LossKind::CrossEntropy,
                                  .progress = {.verbose = true},
                                  .execution = {.max_epochs = 5, .platform = ice::TrainPlatform::Auto}};

  ice::models::AudioClassifier model(shape);
  model.learn(train, valid, options);
  std::cout << "validation accuracy " << model.assess(valid, options.loss).metric << "\n";
  model.save("sounds.model");

  // Later, perhaps in another program: build the same model, load it, name a file.
  ice::models::AudioClassifier restored(shape);
  restored.load("sounds.model");
  const std::string file = valid.files().front();
  std::cout << file << " is: " << ice::sonic::classify(restored, file, train.classes()) << "\n";
}
