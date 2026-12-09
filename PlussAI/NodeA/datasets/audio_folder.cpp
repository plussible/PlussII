#include "pluss/ai/audible/datasets.h"

#include "pluss/ai/audible/transforms/resample.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace pluss::ai::audible {
namespace {

namespace fs = std::filesystem;

[[nodiscard]] bool is_sound_(const fs::path& path) {
  std::string extension = path.extension().string();
  for (char& c : extension) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return extension == ".wav" || extension == ".wave";
}

}  // namespace

Series read_input(const std::string& file, const AudioFolderOptions& options, std::int64_t* rate) {
  const Audio audio = load(file);
  Series x = audio.waveform.to(ScalarType::Float32);
  if (options.mono && x.size(0) > 1) x = x.mean(0, true);
  if (options.sample_rate > 0 && audio.sample_rate != options.sample_rate) {
    x = resample(x, audio.sample_rate, options.sample_rate);
  }
  if (options.samples > 0) {
    const std::int64_t have = x.size(-1);
    if (have > options.samples) {
      x = x.slice(-1, 0, options.samples).contiguous();
    } else if (have < options.samples) {
      const Series quiet = pluss::series::zeros({x.size(0), options.samples - have},
                                                Config{}.with_dtype(ScalarType::Float32));
      x = x.unite({quiet}, 1, true);
    }
  }
  if (rate != nullptr) *rate = options.sample_rate > 0 ? options.sample_rate : audio.sample_rate;
  return options.transform ? options.transform(x) : x;
}

AudioFolder::AudioFolder(const std::string& root, AudioFolderOptions options) : options_(std::move(options)) {
  PLUSS_CHECK(fs::is_directory(root), "audible::AudioFolder: no folder " + root);
  for (const auto& entry : fs::directory_iterator(root)) {
    if (entry.is_directory()) classes_.push_back(entry.path().filename().string());
  }
  std::sort(classes_.begin(), classes_.end());
  PLUSS_CHECK(!classes_.empty(), "audible::AudioFolder: " + root + " has no class subfolders");

  for (std::size_t label = 0; label < classes_.size(); ++label) {
    std::vector<std::string> found;
    for (const auto& entry : fs::recursive_directory_iterator(fs::path(root) / classes_[label])) {
      if (entry.is_regular_file() && is_sound_(entry.path())) found.push_back(entry.path().string());
    }
    PLUSS_CHECK(!found.empty(), "audible::AudioFolder: class " + classes_[label] + " has no WAV files");
    std::sort(found.begin(), found.end());
    files_.insert(files_.end(), found.begin(), found.end());
    labels_.insert(labels_.end(), found.size(), static_cast<std::int64_t>(label));
  }
  // Without a rate to resample to, the files must already share one: the headers say so without reading the samples.
  if (options_.sample_rate == 0) {
    const std::int64_t first = info(files_.front()).sample_rate;
    for (const auto& file : files_) {
      PLUSS_CHECK(info(file).sample_rate == first,
                  "audible::AudioFolder: " + file + " is not at " + std::to_string(first) +
                      " Hz like " + files_.front() + "; set options.sample_rate to resample them to one rate.");
    }
    options_.sample_rate = first;
  }
}

::pluss::loader::DataBatch AudioFolder::get(std::int64_t index) const {
  PLUSS_CHECK(index >= 0 && index < size(), "audible::AudioFolder::get: index out of range");
  ::pluss::loader::DataBatch sample;
  sample.fields.push_back(read_input(files_[index], options_).unsqueeze(0));
  sample.fields.push_back(::pluss::make_series(std::vector<std::int64_t>{labels_[index]}, {1}));
  return sample;
}

}  // namespace pluss::ai::audible
