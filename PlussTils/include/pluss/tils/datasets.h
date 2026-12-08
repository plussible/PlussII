#pragma once

// MNIST, Fashion-MNIST, CIFAR-10 and CIFAR-100 from the files their authors publish, ready for a DataLoader. Nothing is
// downloaded: put the unpacked files in a folder and name it.
//
//   auto train = pluss::datasets::mnist("data/mnist", true);
//   pluss::loader::DataLoader batches(train, {.batch_size = 64, .shuffle = true});
//
// An image is [channels, height, width] Float32 in 0..1, a batch adds a leading dimension; labels are class numbers.

#include <pluss/core.h>
#include <pluss/tils/kit/data_loader.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace pluss::datasets {

// Applied to each image as a batch is made, e.g. an augmentation.
using Transform = std::function<Series(const Series&)>;

class Images final : public loader::Dataset {
public:
  // images [N, channels, height, width] UInt8, labels [N] Int64, both on the CPU.
  Images(Series images, Series labels, std::vector<std::string> classes, Transform transform = {})
      : images_(std::move(images)),
        labels_(std::move(labels)),
        classes_(std::move(classes)),
        transform_(std::move(transform)) {
    PLUSS_CHECK(images_.dim() == 4 && labels_.dim() == 1 && images_.size(0) == labels_.size(0),
                "pluss::datasets: images are [N, channels, height, width] and labels [N]");
  }

  [[nodiscard]] std::int64_t size() const override { return labels_.size(0); }
  [[nodiscard]] const std::vector<std::string>& classes() const noexcept { return classes_; }

  [[nodiscard]] loader::DataBatch get(std::int64_t index) const override {
    PLUSS_CHECK(index >= 0 && index < size(), "pluss::datasets: index out of range");
    Series image = scaled_(images_.slice(0, index, index + 1)).squeeze(0);
    if (transform_) image = transform_(image);
    loader::DataBatch sample;
    sample.fields = {image.unsqueeze(0), labels_.slice(0, index, index + 1)};
    return sample;
  }

  // With nothing to apply per image, the loader batches straight from the whole set.
  [[nodiscard]] std::vector<Series> materialize_fields() const override {
    if (transform_) return {};
    return {scaled_(images_), labels_};
  }

private:
  static Series scaled_(const Series& bytes) { return bytes.to(ScalarType::Float32).div(255.0); }

  Series images_;
  Series labels_;
  std::vector<std::string> classes_;
  Transform transform_;
};

namespace detail {

inline std::vector<std::uint8_t> read_file(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  PLUSS_CHECK(file.good(), "pluss::datasets: cannot read " + path.string() +
                               " (download the dataset and unpack it into that folder)");
  std::vector<std::uint8_t> bytes(static_cast<std::size_t>(file.tellg()));
  file.seekg(0);
  file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  PLUSS_CHECK(file.good(), "pluss::datasets: could not read " + path.string());
  return bytes;
}

inline Series byte_series(const std::vector<std::uint8_t>& values, std::initializer_list<std::int64_t> sizes) {
  Series out = series::empty(sizes, ScalarType::UInt8, pCPU);
  PLUSS_CHECK(static_cast<std::size_t>(out.numel()) == values.size(), "pluss::datasets: unexpected data size");
  std::memcpy(out.raw_data(), values.data(), values.size());
  return out;
}

inline Series label_series(const std::vector<std::int64_t>& labels) {
  return make_series(labels, {static_cast<std::int64_t>(labels.size())});
}

// The IDX format: a magic number naming the type and rank, the sizes as big-endian 32-bit numbers, then the bytes.
struct Idx {
  std::vector<std::int64_t> sizes;
  std::vector<std::uint8_t> values;
};

inline Idx read_idx(const std::filesystem::path& path, std::size_t rank) {
  const std::vector<std::uint8_t> bytes = read_file(path);
  const std::size_t header = 4 + 4 * rank;
  PLUSS_CHECK(bytes.size() >= header && bytes[0] == 0 && bytes[1] == 0 && bytes[2] == 0x08 && bytes[3] == rank,
              "pluss::datasets: " + path.string() + " is not the IDX file expected (unpack a .gz first)");
  Idx out;
  std::int64_t count = 1;
  for (std::size_t d = 0; d < rank; ++d) {
    std::int64_t size = 0;
    for (std::size_t b = 0; b < 4; ++b) size = size * 256 + bytes[4 + 4 * d + b];
    out.sizes.push_back(size);
    count *= size;
  }
  PLUSS_CHECK(bytes.size() == header + static_cast<std::size_t>(count),
              "pluss::datasets: " + path.string() + " is cut short or too long");
  out.values.assign(bytes.begin() + static_cast<std::ptrdiff_t>(header), bytes.end());
  return out;
}

// CIFAR's binary version: records of the label bytes followed by a 3x32x32 image. `label` says which of the label
// bytes is the class.
inline Images read_cifar(const std::vector<std::filesystem::path>& files, std::size_t label_bytes, std::size_t label,
                         std::vector<std::string> classes, Transform transform) {
  constexpr std::size_t kImage = 3 * 32 * 32;
  const std::size_t record = label_bytes + kImage;
  std::vector<std::uint8_t> pixels;
  std::vector<std::int64_t> labels;
  for (const auto& path : files) {
    const std::vector<std::uint8_t> bytes = read_file(path);
    PLUSS_CHECK(!bytes.empty() && bytes.size() % record == 0,
                "pluss::datasets: " + path.string() + " is not a CIFAR binary file");
    for (std::size_t at = 0; at < bytes.size(); at += record) {
      labels.push_back(bytes[at + label]);
      pixels.insert(pixels.end(), bytes.begin() + static_cast<std::ptrdiff_t>(at + label_bytes),
                    bytes.begin() + static_cast<std::ptrdiff_t>(at + record));
    }
  }
  const auto n = static_cast<std::int64_t>(labels.size());
  return Images(byte_series(pixels, {n, 3, 32, 32}), label_series(labels), std::move(classes), std::move(transform));
}

// The class names CIFAR ships, one per line; empty if the file is not there.
inline std::vector<std::string> class_names(const std::filesystem::path& path) {
  std::vector<std::string> names;
  std::ifstream file(path);
  for (std::string line; std::getline(file, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (!line.empty()) names.push_back(line);
  }
  return names;
}

}  // namespace detail

// MNIST or Fashion-MNIST: a folder holding train-images-idx3-ubyte, train-labels-idx1-ubyte and the t10k pair.
// train chooses the 60,000 training images or the 10,000 test images.
inline Images mnist(const std::filesystem::path& folder, bool train, Transform transform = {}) {
  const std::string stem = train ? "train" : "t10k";
  const detail::Idx images = detail::read_idx(folder / (stem + "-images-idx3-ubyte"), 3);
  const detail::Idx labels = detail::read_idx(folder / (stem + "-labels-idx1-ubyte"), 1);
  PLUSS_CHECK(images.sizes[0] == labels.sizes[0], "pluss::datasets::mnist: images and labels differ in number");
  return Images(detail::byte_series(images.values, {images.sizes[0], 1, images.sizes[1], images.sizes[2]}),
                detail::label_series(std::vector<std::int64_t>(labels.values.begin(), labels.values.end())),
                {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"}, std::move(transform));
}

// CIFAR-10, binary version: the cifar-10-batches-bin folder. 50,000 training or 10,000 test images.
inline Images cifar10(const std::filesystem::path& folder, bool train, Transform transform = {}) {
  std::vector<std::filesystem::path> files;
  if (train) {
    for (int i = 1; i <= 5; ++i) files.push_back(folder / ("data_batch_" + std::to_string(i) + ".bin"));
  } else {
    files.push_back(folder / "test_batch.bin");
  }
  return detail::read_cifar(files, 1, 0, detail::class_names(folder / "batches.meta.txt"), std::move(transform));
}

// CIFAR-100, binary version: the cifar-100-binary folder, with its 100 fine classes.
inline Images cifar100(const std::filesystem::path& folder, bool train, Transform transform = {}) {
  return detail::read_cifar({folder / (train ? "train.bin" : "test.bin")}, 2, 1,
                            detail::class_names(folder / "fine_label_names.txt"), std::move(transform));
}

}  // namespace pluss::datasets
