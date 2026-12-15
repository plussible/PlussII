#include "pluss/ai/sonic/datasets.h"

#include "../core/sound_file.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace pluss::ai::sonic {

namespace fs = std::filesystem;

SpeechFolder::SpeechFolder(const std::string& root, SpeechFolderOptions options) : options_(std::move(options)) {
  PLUSS_CHECK(fs::is_directory(root), "sonic::SpeechFolder: no folder " + root);
  PLUSS_CHECK(options_.sample_rate > 0, "sonic::SpeechFolder: sample_rate must be positive.");
  for (const auto& entry : fs::directory_iterator(root)) {
    if (entry.is_regular_file() && detail::is_sound(entry.path())) files_.push_back(entry.path().string());
  }
  PLUSS_CHECK(!files_.empty(), "sonic::SpeechFolder: no WAV files in " + root);
  std::sort(files_.begin(), files_.end());

  std::int64_t samples = 0;
  for (const auto& file : files_) {
    const fs::path transcript = fs::path(file).replace_extension(".txt");
    std::ifstream text(transcript);
    PLUSS_CHECK(text.good(), "sonic::SpeechFolder: " + file + " has no transcript " + transcript.string());
    std::string line;
    std::getline(text, line);
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    texts_.push_back(line);
    labels_.push_back(options_.alphabet.encode(line));
    longest_ = std::max(longest_, static_cast<std::int64_t>(labels_.back().size()));
    if (options_.samples == 0) {
      const AudioInfo about = info(file);
      // the length after resampling, rounded up
      samples = std::max(samples, (about.samples * options_.sample_rate + about.sample_rate - 1) / about.sample_rate);
    }
  }
  if (options_.samples == 0) options_.samples = samples;
  PLUSS_CHECK(longest_ > 0, "sonic::SpeechFolder: every transcript is empty.");
}

::pluss::loader::DataBatch SpeechFolder::get(std::int64_t index) const {
  PLUSS_CHECK(index >= 0 && index < size(), "sonic::SpeechFolder::get: index out of range");
  const auto at = static_cast<std::size_t>(index);
  const Series own = read_input(files_[at], {.sample_rate = options_.sample_rate});
  const std::int64_t heard = std::min(own.size(-1), options_.samples);
  const Series clip = read_input(files_[at], {.sample_rate = options_.sample_rate, .samples = options_.samples});

  std::vector<std::int64_t> letters = labels_[at];
  const auto count = static_cast<std::int64_t>(letters.size());
  letters.resize(static_cast<std::size_t>(longest_), 0);

  ::pluss::loader::DataBatch sample;
  sample.fields.push_back(clip.unsqueeze(0));
  sample.fields.push_back(::pluss::make_series(letters, {1, longest_}));
  sample.fields.push_back(::pluss::make_series(std::vector<std::int64_t>{heard}, {1}));
  sample.fields.push_back(::pluss::make_series(std::vector<std::int64_t>{count}, {1}));
  return sample;
}

}  // namespace pluss::ai::sonic
