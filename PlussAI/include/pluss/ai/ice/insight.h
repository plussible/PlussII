#pragma once

// Ice for pictures: augmentation as a list of steps with one seed, naming or segmenting a picture file with a trained
// model, and the detector. Header only; a program that includes it links the vision library as well as pluss.

#include "pluss/ai/ice.h"
#include "pluss/ai/ice/models/insight/detector.h"

#include <pluss/ai/insight.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace pluss::ai::ice::insight {

namespace image = ::pluss::ai::insight;

// One step of an augmentation. It changes a picture, drawing from `seed`; with `mask` set it is changing that picture's
// mask instead, where only the movement of pixels applies and no new values may appear. A step that can also say where
// the boxes of a picture end up, given the same seed, works for detection too. A function of your own is a step;
// with_boxes() gives it the second function it needs to be used with boxes.
class Step {
public:
  using Picture = std::function<Series(const Series& x, std::uint64_t seed, bool mask)>;
  using Moved = std::function<image::Boxes(const image::Boxes& boxes, std::uint64_t seed)>;

  template <class F>
    requires std::is_invocable_r_v<Series, F, const Series&, std::uint64_t, bool>
  Step(F picture) : picture_(std::move(picture)) {}
  // Not a constructor: one of two arguments would let the braces of an Augment read two steps as one.
  [[nodiscard]] Step with_boxes(Moved boxes) && {
    boxes_ = std::move(boxes);
    return std::move(*this);
  }

  Series operator()(const Series& x, std::uint64_t seed, bool mask) const { return picture_(x, seed, mask); }

  image::Boxes operator()(const image::Boxes& boxes, std::uint64_t seed) const {
    PLUSS_CHECK(static_cast<bool>(boxes_),
                "ice::insight::Step: this step does not say where boxes go; give it a function for them");
    return boxes_(boxes, seed);
  }

private:
  Picture picture_;
  Moved boxes_;
};

namespace detail {

inline image::ResizeOptions resizing(bool mask) {
  return mask ? image::ResizeOptions{.mode = ::pluss::ai::InterpolationMode::Nearest} : image::ResizeOptions{};
}

}  // namespace detail

inline Step hflip(double probability = 0.5) {
  return Step([=](const Series& x, std::uint64_t seed, bool) { return image::random::hflip(x, probability, seed); })
      .with_boxes([=](const image::Boxes& b, std::uint64_t seed) { return image::random::hflip(b, probability, seed); });
}

inline Step vflip(double probability = 0.5) {
  return Step([=](const Series& x, std::uint64_t seed, bool) { return image::random::vflip(x, probability, seed); })
      .with_boxes([=](const image::Boxes& b, std::uint64_t seed) { return image::random::vflip(b, probability, seed); });
}

inline Step rotate(double degrees) {
  return Step([=](const Series& x, std::uint64_t seed, bool) { return image::random::rotate(x, degrees, {}, seed); })
      .with_boxes([=](const image::Boxes& b, std::uint64_t seed) { return image::random::rotate(b, degrees, {}, seed); });
}

inline Step affine(image::AffineRange range) {
  return Step([=](const Series& x, std::uint64_t seed, bool) { return image::random::affine(x, range, {}, seed); })
      .with_boxes([=](const image::Boxes& b, std::uint64_t seed) { return image::random::affine(b, range, {}, seed); });
}

inline Step crop(std::array<std::int64_t, 2> size) {
  return Step([=](const Series& x, std::uint64_t seed, bool) { return image::random::crop(x, size, seed); })
      .with_boxes([=](const image::Boxes& b, std::uint64_t seed) { return image::random::crop(b, size, seed); });
}

// Every picture brought to one size, so that they batch.
inline Step resize(std::array<std::int64_t, 2> size) {
  return Step([=](const Series& x, std::uint64_t, bool mask) { return image::resize(x, size, detail::resizing(mask)); })
      .with_boxes([=](const image::Boxes& b, std::uint64_t) { return image::resize(b, size); });
}

inline Step resized_crop(std::array<std::int64_t, 2> size, image::CropRange range = {}) {
  return Step([=](const Series& x, std::uint64_t seed, bool mask) {
            return image::random::resized_crop(x, size, range, detail::resizing(mask), seed);
          })
      .with_boxes([=](const image::Boxes& b, std::uint64_t seed) {
            return image::random::resized_crop(b, size, range, {}, seed);
          });
}

inline Step jitter(image::Jitter amounts) {
  return Step([=](const Series& x, std::uint64_t seed, bool mask) {
            return mask ? x : image::random::color_jitter(x, amounts, seed);
          })
      .with_boxes([](const image::Boxes& b, std::uint64_t) { return b; });
}

// The steps in order, each call with new draws that follow from the seed (0: the next of pluss::rng_seed's). Give it as
// the transform of an ImageFolder, a SegmentationFolder or a DetectionSet.
class Augment {
public:
  Augment(std::initializer_list<Step> steps, std::uint64_t seed = 0)
      : steps_(steps), seed_(::pluss::tils::seed_or_next(seed)) {}

  Series operator()(const Series& picture) const { return run_(picture, next_(), false); }

  // A picture and its mask, moved alike.
  std::pair<Series, Series> operator()(const Series& picture, const Series& mask) const {
    const std::uint64_t seed = next_();
    return {run_(picture, seed, false), run_(mask, seed, true)};
  }

  // A picture and its boxes, moved alike.
  std::pair<Series, image::Boxes> operator()(const Series& picture, const image::Boxes& boxes) const {
    const std::uint64_t seed = next_();
    image::Boxes moved = boxes;
    for (std::size_t i = 0; i < steps_.size(); ++i) moved = steps_[i](moved, ::pluss::tils::derive_seed(seed, i));
    return {run_(picture, seed, false), moved};
  }

private:
  std::uint64_t next_() const { return ::pluss::tils::derive_seed(seed_, ++*drawn_); }

  Series run_(const Series& x, std::uint64_t seed, bool mask) const {
    Series out = x;
    for (std::size_t i = 0; i < steps_.size(); ++i) out = steps_[i](out, ::pluss::tils::derive_seed(seed, i), mask);
    return out;
  }

  std::vector<Step> steps_;
  std::uint64_t seed_;
  std::shared_ptr<std::atomic<std::uint64_t>> drawn_ = std::make_shared<std::atomic<std::uint64_t>>(0);
};

// A picture as ImageNet-pretrained models expect it: the shorter edge resized to 256, the centre 224x224, each channel
// normalised. Use it as the transform of a dataset (after an augmentation, if any).
inline Series imagenet(const Series& picture) {
  const Series square = image::center_crop(image::resize(picture, std::int64_t{256}), {224, 224});
  return image::normalize(square, {0.485, 0.456, 0.406}, {0.229, 0.224, 0.225});
}

// The class name a trained model gives a picture file. `options` must read it as the training pictures were read.
inline std::string classify(const Model& model, const std::string& file, const std::vector<std::string>& classes,
                            const image::ImageFolderOptions& options = {}) {
  const Series scores = model.infer(image::read_input(file, options).unsqueeze(0));
  const auto best = static_cast<std::size_t>(scores.argmax().to(pluss::pCPU).item<std::int64_t>());
  PLUSS_CHECK(best < classes.size(), "ice::insight::classify: the model has more classes than there are names");
  return classes[best];
}

// The class of every pixel of a picture file, [height, width].
inline Series segment(const Model& model, const std::string& file, const image::ImageFolderOptions& options = {}) {
  return model.infer(image::read_input(file, options).unsqueeze(0)).argmax(1).squeeze(0).to(pluss::pCPU);
}

// Intersection over union of each class across a set, averaged over the classes that occur: what segmentation is
// judged by, since pixel accuracy is high whenever the background is large.
inline double mean_iou(const Model& model, const image::SegmentationFolder& data, std::int64_t classes) {
  PLUSS_CHECK(classes > 0, "ice::insight::mean_iou: classes must be positive");
  std::vector<std::int64_t> both(static_cast<std::size_t>(classes), 0);
  std::vector<std::int64_t> either(static_cast<std::size_t>(classes), 0);
  const auto count = [](const Series& where) {
    return where.to(ScalarType::Int64).sum().item<std::int64_t>();
  };
  ::pluss::loader::DataLoader batches(data);
  for (const auto& batch : batches) {
    const Series guess = model.infer(batch.x()).argmax(1).to(pluss::pCPU);
    const Series truth = batch.y().to(pluss::pCPU);
    for (std::int64_t c = 0; c < classes; ++c) {
      const Series guessed = guess.eq(c);
      const Series actual = truth.eq(c);
      both[c] += count(guessed.logical_and(actual));
      either[c] += count(guessed.logical_or(actual));
    }
  }
  double total = 0;
  std::int64_t present = 0;
  for (std::int64_t c = 0; c < classes; ++c) {
    if (either[c] == 0) continue;
    total += static_cast<double>(both[c]) / static_cast<double>(either[c]);
    ++present;
  }
  return total / static_cast<double>(present);
}

}  // namespace pluss::ai::ice::insight
