#pragma once

// Datasets of sound files, for a pluss::loader::DataLoader.

#include <pluss/ai/audible/io.h>
#include <pluss/ai/audible/text.h>
#include <pluss/tils/kit/data_loader.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace pluss::ai::audible {

struct AudioFolderOptions {
  std::int64_t sample_rate = 0;  // files at another rate are resampled to this; 0 requires them all to agree
  std::int64_t samples = 0;      // every clip is cut or padded with silence to this, so that they batch; 0 keeps it
  bool mono = true;              // average the channels into one
  // Applied to each clip after the above, e.g. a spectrogram or an augmentation.
  std::function<::pluss::Series(const ::pluss::Series&)> transform{};
};

// A clip as a model takes it from a dataset: [channels, samples] Float32 in -1..1, read with these options.
// `rate` receives the clip's sample rate when given.
::pluss::Series read_input(const std::string& file, const AudioFolderOptions& options = {}, std::int64_t* rate = nullptr);

// A folder with one subfolder per class: root/dog/1.wav, root/rain/7.wav, ... The classes are the subfolder names in
// sorted order, and a sample is its clip [1, channels, samples] and class number [1]. Files are read when a batch asks
// for them.
class AudioFolder final : public ::pluss::loader::Dataset {
public:
  explicit AudioFolder(const std::string& root, AudioFolderOptions options = {});

  [[nodiscard]] std::int64_t size() const override { return static_cast<std::int64_t>(files_.size()); }
  [[nodiscard]] ::pluss::loader::DataBatch get(std::int64_t index) const override;

  [[nodiscard]] const std::vector<std::string>& classes() const noexcept { return classes_; }
  [[nodiscard]] const std::vector<std::string>& files() const noexcept { return files_; }
  // The rate of every clip it gives.
  [[nodiscard]] std::int64_t sample_rate() const noexcept { return options_.sample_rate; }

private:
  AudioFolderOptions options_;
  std::vector<std::string> classes_;
  std::vector<std::string> files_;
  std::vector<std::int64_t> labels_;
};

struct SpeechFolderOptions {
  std::int64_t sample_rate = 16000;  // files at another rate are resampled to this
  std::int64_t samples = 0;          // clips are padded with silence to this; 0: the longest clip in the folder
  Alphabet alphabet{};
};

// Recordings and what is said in them: root/7.wav goes with root/7.txt, one line of text. Mono. A sample is the clip
// [1, 1, samples], the letters' class numbers [1, longest] padded with 0, the clip's own length in samples [1] and
// the transcript's length [1] - what a recogniser's CTC loss needs.
class SpeechFolder final : public ::pluss::loader::Dataset {
public:
  explicit SpeechFolder(const std::string& root, SpeechFolderOptions options = {});

  [[nodiscard]] std::int64_t size() const override { return static_cast<std::int64_t>(files_.size()); }
  [[nodiscard]] ::pluss::loader::DataBatch get(std::int64_t index) const override;

  [[nodiscard]] const std::vector<std::string>& files() const noexcept { return files_; }
  [[nodiscard]] const std::vector<std::string>& texts() const noexcept { return texts_; }

private:
  SpeechFolderOptions options_;
  std::vector<std::string> files_;
  std::vector<std::string> texts_;
  std::vector<std::vector<std::int64_t>> labels_;
  std::int64_t longest_ = 0;
};

}  // namespace pluss::ai::audible
