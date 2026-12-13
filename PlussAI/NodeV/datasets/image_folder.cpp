#include <pluss/ai/insight/datasets.h>

#include <pluss/ai/insight/transforms/convert.h>

#include "files.h"

#include <algorithm>
#include <map>
#include <filesystem>
#include <tuple>

namespace pluss::ai::insight {

namespace fs = std::filesystem;
using detail::is_image;
using detail::load_still;
::pluss::Series read_input(const std::string& file, const ImageFolderOptions& options) {
  ::pluss::Series image = to_dtype(load_still(file, options.mode), ::pluss::ScalarType::Float32, true);
  return options.transform ? options.transform(image) : image;
}

ImageFolder::ImageFolder(const std::string& root, ImageFolderOptions options) : options_(std::move(options)) {
  PLUSS_CHECK(fs::is_directory(root), "insight::ImageFolder: no folder " + root);
  for (const auto& entry : fs::directory_iterator(root)) {
    if (entry.is_directory()) classes_.push_back(entry.path().filename().string());
  }
  std::sort(classes_.begin(), classes_.end());
  PLUSS_CHECK(!classes_.empty(), "insight::ImageFolder: " + root + " has no class subfolders");

  for (std::size_t label = 0; label < classes_.size(); ++label) {
    std::vector<std::string> found;
    for (const auto& entry : fs::recursive_directory_iterator(fs::path(root) / classes_[label])) {
      if (entry.is_regular_file() && is_image(entry.path())) found.push_back(entry.path().string());
    }
    PLUSS_CHECK(!found.empty(), "insight::ImageFolder: class " + classes_[label] + " has no images");
    std::sort(found.begin(), found.end());
    files_.insert(files_.end(), found.begin(), found.end());
    labels_.insert(labels_.end(), found.size(), static_cast<std::int64_t>(label));
  }
}

::pluss::loader::DataBatch ImageFolder::get(std::int64_t index) const {
  PLUSS_CHECK(index >= 0 && index < size(), "insight::ImageFolder::get: index out of range");
  ::pluss::loader::DataBatch sample;
  sample.fields.push_back(read_input(files_[index], options_).unsqueeze(0));
  sample.fields.push_back(::pluss::make_series(std::vector<std::int64_t>{labels_[index]}, {1}));
  return sample;
}

SegmentationFolder::SegmentationFolder(const std::string& root, SegmentationOptions options)
    : options_(std::move(options)) {
  const fs::path images = fs::path(root) / "images";
  const fs::path masks = fs::path(root) / "masks";
  PLUSS_CHECK(fs::is_directory(images) && fs::is_directory(masks),
              "insight::SegmentationFolder: " + root + " needs images/ and masks/ subfolders");
  for (const auto& entry : fs::directory_iterator(images)) {
    if (entry.is_regular_file() && is_image(entry.path())) images_.push_back(entry.path().string());
  }
  std::sort(images_.begin(), images_.end());
  PLUSS_CHECK(!images_.empty(), "insight::SegmentationFolder: no images in " + images.string());
  for (const auto& image : images_) {
    const fs::path mask = masks / (fs::path(image).stem().string() + ".png");
    PLUSS_CHECK(fs::is_regular_file(mask), "insight::SegmentationFolder: " + image + " has no mask " + mask.string());
    masks_.push_back(mask.string());
  }
}

::pluss::loader::DataBatch SegmentationFolder::get(std::int64_t index) const {
  PLUSS_CHECK(index >= 0 && index < size(), "insight::SegmentationFolder::get: index out of range");
  ::pluss::Series image = read_input(images_[index], {.mode = options_.mode});
  ::pluss::Series mask = load_still(masks_[index], ImageReadMode::Gray);
  PLUSS_CHECK(image.size(-1) == mask.size(-1) && image.size(-2) == mask.size(-2),
              "insight::SegmentationFolder: " + images_[index] + " and its mask differ in size");
  if (options_.transform) std::tie(image, mask) = options_.transform(image, mask);
  ::pluss::loader::DataBatch sample;
  sample.fields.push_back(image.unsqueeze(0));
  sample.fields.push_back(mask.to(::pluss::ScalarType::Int64));
  return sample;
}

PairedFolder::PairedFolder(const std::string& root, PairedOptions options) : options_(std::move(options)) {
  const fs::path inputs = fs::path(root) / "inputs";
  const fs::path targets = fs::path(root) / "targets";
  PLUSS_CHECK(fs::is_directory(inputs) && fs::is_directory(targets),
              "insight::PairedFolder: " + root + " needs inputs/ and targets/ subfolders");
  std::map<std::string, std::string> by_name;
  for (const auto& entry : fs::directory_iterator(targets)) {
    if (!entry.is_regular_file() || !is_image(entry.path())) continue;
    const bool first = by_name.emplace(entry.path().stem().string(), entry.path().string()).second;
    PLUSS_CHECK(first, "insight::PairedFolder: two targets are named " + entry.path().stem().string());
  }
  for (const auto& entry : fs::directory_iterator(inputs)) {
    if (entry.is_regular_file() && is_image(entry.path())) inputs_.push_back(entry.path().string());
  }
  std::sort(inputs_.begin(), inputs_.end());
  PLUSS_CHECK(!inputs_.empty(), "insight::PairedFolder: no images in " + inputs.string());
  for (const auto& input : inputs_) {
    const auto found = by_name.find(fs::path(input).stem().string());
    PLUSS_CHECK(found != by_name.end(), "insight::PairedFolder: " + input + " has no target");
    targets_.push_back(found->second);
  }
}

PairedFolder PairedFolder::spoiled(const std::string& root,
                                   std::function<::pluss::Series(const ::pluss::Series&)> spoil, PairedOptions options) {
  PLUSS_CHECK(static_cast<bool>(spoil), "insight::PairedFolder::spoiled: no function to make the inputs");
  PLUSS_CHECK(fs::is_directory(root), "insight::PairedFolder: " + root + " is not a folder");
  PairedFolder pairs;
  pairs.options_ = std::move(options);
  pairs.spoil_ = std::move(spoil);
  for (const auto& entry : fs::recursive_directory_iterator(root)) {
    if (entry.is_regular_file() && is_image(entry.path())) pairs.targets_.push_back(entry.path().string());
  }
  std::sort(pairs.targets_.begin(), pairs.targets_.end());
  PLUSS_CHECK(!pairs.targets_.empty(), "insight::PairedFolder: no images below " + root);
  return pairs;
}

::pluss::loader::DataBatch PairedFolder::get(std::int64_t index) const {
  PLUSS_CHECK(index >= 0 && index < size(), "insight::PairedFolder::get: index out of range");
  ::pluss::Series target = read_input(targets_[index], {.mode = options_.mode});
  ::pluss::Series input = spoil_ ? spoil_(target) : read_input(inputs_[index], {.mode = options_.mode});
  if (options_.transform) std::tie(input, target) = options_.transform(input, target);
  ::pluss::loader::DataBatch sample;
  sample.fields.push_back(input.unsqueeze(0));
  sample.fields.push_back(target.unsqueeze(0));
  return sample;
}

}  // namespace pluss::ai::insight
