#pragma once

#include "../Module.h"

#include <string>
#include <vector>

namespace pluss::ai {

namespace detail {

// The extents ahead of the last three (channels, height, width), kept as they are.
inline std::vector<std::int64_t> leading_(const Series& x, std::int64_t factor, const char* what) {
  PLUSS_CHECK(x.defined() && x.dim() >= 3, std::string(what) + ": expected [..., channels, height, width]");
  PLUSS_CHECK(factor >= 1, std::string(what) + ": the factor must be at least 1");
  const auto sizes = x.sizes();
  return {sizes.begin(), sizes.end() - 3};
}

}  // namespace detail

// [..., channels * r * r, height, width] to [..., channels, height * r, width * r]: each group of r * r channels is laid
// out as an r by r block of pixels, as torch.nn.functional.pixel_shuffle does. Super-resolution models end with it.
inline Series pixel_shuffle(const Series& x, std::int64_t factor) {
  std::vector<std::int64_t> shape = detail::leading_(x, factor, "pluss::ai::pixel_shuffle");
  const std::int64_t before = static_cast<std::int64_t>(shape.size());
  const std::int64_t channels = x.size(-3), height = x.size(-2), width = x.size(-1);
  PLUSS_CHECK(channels % (factor * factor) == 0,
              "pluss::ai::pixel_shuffle: the number of channels must divide by the factor squared");
  const std::int64_t out = channels / (factor * factor);

  std::vector<std::int64_t> split = shape;
  split.insert(split.end(), {out, factor, factor, height, width});
  std::vector<std::int64_t> order;
  for (std::int64_t i = 0; i < before; ++i) order.push_back(i);
  for (const std::int64_t i : {0, 3, 1, 4, 2}) order.push_back(before + i);  // channels, height, r, width, r
  shape.insert(shape.end(), {out, height * factor, width * factor});
  return x.reshape(split).permute(order).contiguous().reshape(shape);
}

// The inverse of pixel_shuffle: [..., channels, height * r, width * r] to [..., channels * r * r, height, width].
inline Series pixel_unshuffle(const Series& x, std::int64_t factor) {
  std::vector<std::int64_t> shape = detail::leading_(x, factor, "pluss::ai::pixel_unshuffle");
  const std::int64_t before = static_cast<std::int64_t>(shape.size());
  const std::int64_t channels = x.size(-3), height = x.size(-2), width = x.size(-1);
  PLUSS_CHECK(height % factor == 0 && width % factor == 0,
              "pluss::ai::pixel_unshuffle: the height and width must divide by the factor");

  std::vector<std::int64_t> split = shape;
  split.insert(split.end(), {channels, height / factor, factor, width / factor, factor});
  std::vector<std::int64_t> order;
  for (std::int64_t i = 0; i < before; ++i) order.push_back(i);
  for (const std::int64_t i : {0, 2, 4, 1, 3}) order.push_back(before + i);  // channels, r, r, height, width
  shape.insert(shape.end(), {channels * factor * factor, height / factor, width / factor});
  return x.reshape(split).permute(order).contiguous().reshape(shape);
}

namespace nn {

class PLUSS_API PixelShuffleImpl final : public Module {
public:
  explicit PixelShuffleImpl(std::int64_t factor) : factor_(factor) {}

  [[nodiscard]] Series forward(const Series& x) const { return ::pluss::ai::pixel_shuffle(x, factor_); }
  Series operator()(const Series& x) const { return forward(x); }
  PixelShuffleImpl* operator->() noexcept { return this; }
  const PixelShuffleImpl* operator->() const noexcept { return this; }

private:
  std::int64_t factor_;
};
PLUSS_MODULE_IMPL(PixelShuffle, PixelShuffleImpl);

class PLUSS_API PixelUnshuffleImpl final : public Module {
public:
  explicit PixelUnshuffleImpl(std::int64_t factor) : factor_(factor) {}

  [[nodiscard]] Series forward(const Series& x) const { return ::pluss::ai::pixel_unshuffle(x, factor_); }
  Series operator()(const Series& x) const { return forward(x); }
  PixelUnshuffleImpl* operator->() noexcept { return this; }
  const PixelUnshuffleImpl* operator->() const noexcept { return this; }

private:
  std::int64_t factor_;
};
PLUSS_MODULE_IMPL(PixelUnshuffle, PixelUnshuffleImpl);

}  // namespace nn
}  // namespace pluss::ai
