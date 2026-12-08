#pragma once

// Datasets of images, for a pluss::loader::DataLoader.

#include <pluss/ai/vision/io.h>
#include <pluss/ai/vision/ops.h>
#include <pluss/ai/vision/transforms/geometry.h>
#include <pluss/tils/kit/data_loader.h>

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace pluss::ai::vision {

struct ImageFolderOptions {
  ImageReadMode mode = ImageReadMode::Rgb;  // every file is read with these channels, so that they batch
  // Applied to each image after it is read, as Float32 in 0..1, e.g. a resize when the files differ in size.
  std::function<::pluss::Series(const ::pluss::Series&)> transform{};
};

// A picture as a model takes it from a dataset: [channels, height, width] Float32 in 0..1, read with these options.
::pluss::Series read_input(const std::string& file, const ImageFolderOptions& options = {});

// A folder with one subfolder per class: root/cat/1.png, root/dog/7.jpg, ... As in torchvision, the classes are the
// subfolder names in sorted order, and a sample is its image [1, channels, height, width] and class number [1].
// Files are read when a batch asks for them. JPEG, PNG and WebP files are taken, wherever they sit below the class.
class ImageFolder final : public ::pluss::loader::Dataset {
public:
  explicit ImageFolder(const std::string& root, ImageFolderOptions options = {});

  [[nodiscard]] std::int64_t size() const override { return static_cast<std::int64_t>(files_.size()); }
  [[nodiscard]] ::pluss::loader::DataBatch get(std::int64_t index) const override;

  [[nodiscard]] const std::vector<std::string>& classes() const noexcept { return classes_; }
  [[nodiscard]] const std::vector<std::string>& files() const noexcept { return files_; }

private:
  ImageFolderOptions options_;
  std::vector<std::string> classes_;
  std::vector<std::string> files_;
  std::vector<std::int64_t> labels_;
};

struct SegmentationOptions {
  ImageReadMode mode = ImageReadMode::Rgb;
  // Applied to each picture and its mask together, e.g. a flip of both. The picture is Float32 in 0..1 and the mask
  // [1, height, width] class numbers.
  std::function<std::pair<::pluss::Series, ::pluss::Series>(const ::pluss::Series&, const ::pluss::Series&)> transform{};
};

// Pictures and their masks: root/images/7.png goes with root/masks/7.png, a grayscale PNG whose value at each pixel is
// the class of that pixel (0, 1, 2, ...). A sample is its image [1, channels, height, width] and mask [1, height, width].
class SegmentationFolder final : public ::pluss::loader::Dataset {
public:
  explicit SegmentationFolder(const std::string& root, SegmentationOptions options = {});

  [[nodiscard]] std::int64_t size() const override { return static_cast<std::int64_t>(images_.size()); }
  [[nodiscard]] ::pluss::loader::DataBatch get(std::int64_t index) const override;

  [[nodiscard]] const std::vector<std::string>& files() const noexcept { return images_; }

private:
  SegmentationOptions options_;
  std::vector<std::string> images_;
  std::vector<std::string> masks_;
};

struct PairedOptions {
  ImageReadMode mode = ImageReadMode::Rgb;
  // Applied to each input and its target together, e.g. a flip of both or a matching crop. Both are Float32 in 0..1.
  std::function<std::pair<::pluss::Series, ::pluss::Series>(const ::pluss::Series&, const ::pluss::Series&)> transform{};
};

// Pairs of pictures, for models that turn one picture into another: denoising, super-resolution, colouring. A sample is
// the input [1, channels, height, width] and the target [1, channels, height', width'], whose sizes may differ.
class PairedFolder final : public ::pluss::loader::Dataset {
public:
  // Ready pairs: root/inputs/7.png goes with the file of the same name, whatever its extension, in root/targets.
  explicit PairedFolder(const std::string& root, PairedOptions options = {});

  // Pictures wherever they sit below `root` are the targets, and `spoil` makes each one's input as it is read, e.g.
  // by adding noise (fresh noise every time) or by shrinking it.
  static PairedFolder spoiled(const std::string& root,
                              std::function<::pluss::Series(const ::pluss::Series&)> spoil, PairedOptions options = {});

  [[nodiscard]] std::int64_t size() const override { return static_cast<std::int64_t>(targets_.size()); }
  [[nodiscard]] ::pluss::loader::DataBatch get(std::int64_t index) const override;

  [[nodiscard]] const std::vector<std::string>& files() const noexcept { return targets_; }

private:
  PairedFolder() = default;

  PairedOptions options_;
  std::function<::pluss::Series(const ::pluss::Series&)> spoil_;
  std::vector<std::string> inputs_;  // empty when the inputs are made from the targets
  std::vector<std::string> targets_;
};

struct DetectionOptions {
  ImageReadMode mode = ImageReadMode::Rgb;
  // Applied to each picture and its boxes together, e.g. a resize to one size so that pictures batch, or a flip of both.
  // Boxes left narrower or shorter than a pixel are dropped, with their classes.
  std::function<std::pair<::pluss::Series, Boxes>(const ::pluss::Series&, const Boxes&)> transform{};
};

// Pictures with the boxes of the objects in them. A sample has three fields: the picture [1, channels, height, width]
// Float32 in 0..1, its objects [M, 5] Float32 (class, x1, y1, x2, y2 in pixels), and their number [1] Int64. A batch
// puts the pictures side by side and the objects of all of them one after another, with the numbers telling whose are
// whose: nothing is padded, and split_objects takes them apart again.
class DetectionSet : public ::pluss::loader::Dataset {
public:
  [[nodiscard]] std::int64_t size() const override { return static_cast<std::int64_t>(files_.size()); }
  [[nodiscard]] ::pluss::loader::DataBatch get(std::int64_t index) const override;

  [[nodiscard]] const std::vector<std::string>& classes() const noexcept { return classes_; }
  [[nodiscard]] const std::vector<std::string>& files() const noexcept { return files_; }
  // The objects of one picture as the file gives them, before any transform.
  [[nodiscard]] ops::Objects objects(std::int64_t index) const;

protected:
  // One object of a picture: its class and box. With `relative` the box is in shares of the picture's width and height.
  struct Marked {
    std::int64_t label;
    std::array<float, 4> box;
  };

  DetectionSet(DetectionOptions options, bool relative) : options_(std::move(options)), relative_(relative) {}

  DetectionOptions options_;
  bool relative_;
  std::vector<std::string> classes_;
  std::vector<std::string> files_;
  std::vector<std::vector<Marked>> marks_;
};

// The YOLO layout: root/images/7.jpg goes with root/labels/7.txt, one object per line as "class centre_x centre_y width
// height", the four in shares of the picture. A picture without a label file has no objects. root/classes.txt, one name
// per line, names the classes; without it they are named by their numbers.
class DetectionFolder final : public DetectionSet {
public:
  explicit DetectionFolder(const std::string& root, DetectionOptions options = {});
};

// A COCO annotation file and the folder of its pictures. Classes are the file's categories in the order of their ids.
// Annotations marked as crowds are left out.
class CocoDetection final : public DetectionSet {
public:
  CocoDetection(const std::string& images, const std::string& annotations, DetectionOptions options = {});
};

// The objects of each picture of a batch, from its second and third fields.
std::vector<ops::Objects> split_objects(const ::pluss::Series& objects, const ::pluss::Series& counts);

}  // namespace pluss::ai::vision
