#pragma once

// The taps of one pass along an axis: for every output position, the input positions that contribute and their weights.
// The interpolation modes differ only in how these are made, and the gradient of a pass is a pass with the transposed
// taps. The CPU, Metal and CUDA kernels all read this layout.

#include <pluss/ai/interpolate.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>


namespace pluss::ai::detail::plane {

constexpr int kMaxPrecisionBits = 22;  // fraction bits of the integer weights, as torch bounds them
constexpr int kWeightBits = 15;        // magnitude bits of an int16 weight

// The taps of one pass: output position i reads index[i * width + j] with weight[i * width + j] for j < count[i].
template <class W>
struct Taps {
  std::int64_t out = 0;
  std::int64_t width = 0;
  std::vector<std::int32_t> count;
  std::vector<std::int32_t> index;
  std::vector<W> weight;

  Taps(std::int64_t out_, std::int64_t width_)
      : out(out_), width(width_), count(out_, 0), index(out_ * width_, 0), weight(out_ * width_, W(0)) {}

  void add(std::int64_t i, std::int64_t source, W w) {
    const std::int64_t at = i * width + count[i]++;
    index[at] = static_cast<std::int32_t>(source);
    weight[at] = w;
  }

  // The taps of the transposed pass over `in` input positions: where each input position went, and with what weight.
  Taps transposed(std::int64_t in) const {
    std::vector<std::int64_t> uses(in, 0);
    for (std::int64_t i = 0; i < out; ++i) {
      for (std::int32_t j = 0; j < count[i]; ++j) ++uses[index[i * width + j]];
    }
    std::int64_t widest = 1;
    for (const std::int64_t n : uses) widest = std::max(widest, n);
    Taps back(in, widest);
    for (std::int64_t i = 0; i < out; ++i) {
      for (std::int32_t j = 0; j < count[i]; ++j) back.add(index[i * width + j], i, weight[i * width + j]);
    }
    return back;
  }
};

template <class W>
W linear_filter(W x) {
  x = std::abs(x);
  return x < W(1) ? W(1) - x : W(0);
}

// The cubic convolution kernel with free parameter a.
template <class W>
W cubic_filter(W x, W a) {
  x = std::abs(x);
  if (x < W(1)) return ((a + W(2)) * x - (a + W(3))) * x * x + W(1);
  if (x < W(2)) return ((a * x - W(5) * a) * x + W(8) * a) * x - W(4) * a;
  return W(0);
}

template <class W>
Taps<W> nearest_taps(std::int64_t in, std::int64_t out, bool exact) {
  Taps<W> taps(out, 1);
  const float scale = static_cast<float>(static_cast<double>(in) / static_cast<double>(out));
  for (std::int64_t i = 0; i < out; ++i) {
    std::int64_t source = i;
    if (exact) {
      source = static_cast<std::int64_t>(std::floor((static_cast<float>(i) + 0.5f) * scale));
    } else if (out == 2 * in) {
      source = i >> 1;
    } else if (out != in) {
      source = static_cast<std::int64_t>(std::floor(static_cast<float>(i) * scale));
    }
    taps.add(i, std::min(source, in - 1), W(1));
  }
  return taps;
}

// Bilinear and bicubic without antialiasing: two or four neighbours of the source position.
template <class W>
Taps<W> neighbour_taps(std::int64_t in, std::int64_t out, bool cubic, bool align_corners) {
  const std::int64_t width = cubic ? 4 : 2;
  const W a = W(-0.75);
  const W scale = align_corners ? (out > 1 ? static_cast<W>(in - 1) / static_cast<W>(out - 1) : W(0))
                                : static_cast<W>(in) / static_cast<W>(out);
  Taps<W> taps(out, width);
  for (std::int64_t i = 0; i < out; ++i) {
    W source = align_corners ? scale * static_cast<W>(i) : scale * (static_cast<W>(i) + W(0.5)) - W(0.5);
    if (!cubic && source < W(0)) source = W(0);
    const std::int64_t at = std::min(static_cast<std::int64_t>(std::floor(source)), in - 1);
    const W lambda = std::clamp(source - static_cast<W>(at), W(0), W(1));
    if (!cubic) {
      taps.add(i, at, W(1) - lambda);
      taps.add(i, at + (at < in - 1 ? 1 : 0), lambda);
      continue;
    }
    const W weights[4] = {cubic_filter(lambda + W(1), a), cubic_filter(lambda, a), cubic_filter(W(1) - lambda, a),
                          cubic_filter(W(2) - lambda, a)};
    for (std::int64_t j = 0; j < width; ++j) taps.add(i, std::clamp<std::int64_t>(at + j - 1, 0, in - 1), weights[j]);
  }
  return taps;
}

// Antialiased filters: the support grows with the shrink factor, and the weights are normalised over what falls inside
// the input.
template <class W>
Taps<W> antialias_taps(std::int64_t in, std::int64_t out, bool cubic, bool align_corners) {
  const W a = W(-0.5);
  const W scale = align_corners ? (out > 1 ? static_cast<W>(in - 1) / static_cast<W>(out - 1) : W(0))
                                : static_cast<W>(in) / static_cast<W>(out);
  const W radius = cubic ? W(2) : W(1);
  const W support = scale >= W(1) ? radius * scale : radius;
  const std::int64_t width = static_cast<std::int64_t>(std::ceil(support)) * 2 + 1;
  const W inverse = scale >= W(1) ? W(1) / scale : W(1);
  Taps<W> taps(out, width);
  for (std::int64_t i = 0; i < out; ++i) {
    const W centre = scale * (static_cast<W>(i) + W(0.5));
    const std::int64_t first = std::max<std::int64_t>(static_cast<std::int64_t>(centre - support + W(0.5)), 0);
    const std::int64_t last = std::min<std::int64_t>(static_cast<std::int64_t>(centre + support + W(0.5)), in);
    const std::int64_t size = std::clamp<std::int64_t>(last - first, 0, width);
    W total = W(0);
    for (std::int64_t j = 0; j < size; ++j) {
      const W x = (static_cast<W>(j + first) - centre + W(0.5)) * inverse;
      const W w = cubic ? cubic_filter(x, a) : linear_filter(x);
      taps.add(i, first + j, w);
      total += w;
    }
    if (total != W(0)) {
      for (std::int64_t j = 0; j < size; ++j) taps.weight[i * width + j] /= total;
    }
  }
  return taps;
}

// Integer input without antialiasing: the weights that fall outside the input are gathered onto the edge pixel before
// they are turned into integers.
inline Taps<double> edge_gathered_taps(std::int64_t in, std::int64_t out, bool cubic, bool align_corners) {
  const std::int64_t width = cubic ? 4 : 2;
  const std::int64_t support = width / 2;
  const double scale = align_corners ? (out > 1 ? static_cast<double>(in - 1) / static_cast<double>(out - 1) : 0.0)
                                     : static_cast<double>(in) / static_cast<double>(out);
  Taps<double> taps(out, width);
  for (std::int64_t i = 0; i < out; ++i) {
    double source = align_corners ? scale * static_cast<double>(i) : scale * (static_cast<double>(i) + 0.5) - 0.5;
    if (!cubic && source < 0.0) source = 0.0;
    const std::int64_t at = std::min(static_cast<std::int64_t>(std::floor(source)), in - 1);
    const double lambda = std::clamp(source - static_cast<double>(at), 0.0, 1.0);
    const std::int64_t low = at - support + 1;
    const std::int64_t first = std::max<std::int64_t>(low, 0);
    const std::int64_t size = std::clamp<std::int64_t>(std::min(at + support + 1, in) - first, 0, width);
    std::vector<double> gathered(width, 0.0);
    std::int64_t slot = 0;
    for (std::int64_t j = 0; j < width; ++j) {
      const double x = static_cast<double>(j + 1 - support) - lambda;
      const double w = cubic ? cubic_filter(x, -0.75) : linear_filter(x);
      if (low + j <= 0) {
        slot = 0;
      } else if (low + j >= in - 1) {
        slot = size - 1;
      }
      gathered[slot] += w;
      ++slot;
    }
    for (std::int64_t j = 0; j < size; ++j) taps.add(i, first + j, gathered[j]);
  }
  return taps;
}

template <class W>
Taps<W> make_taps(std::int64_t in, std::int64_t out, const InterpolateOptions& options) {
  switch (options.mode) {
    case InterpolationMode::Nearest: return nearest_taps<W>(in, out, false);
    case InterpolationMode::NearestExact: return nearest_taps<W>(in, out, true);
    default: break;
  }
  const bool cubic = options.mode == InterpolationMode::Bicubic;
  if (options.antialias) return antialias_taps<W>(in, out, cubic, options.align_corners);
  return neighbour_taps<W>(in, out, cubic, options.align_corners);
}

// Weights as int16 fixed point with as many fraction bits as the largest one leaves room for.
struct FixedTaps {
  Taps<std::int16_t> taps;
  int precision = 0;
};

inline FixedTaps to_fixed(const Taps<double>& real) {
  const double largest = *std::max_element(real.weight.begin(), real.weight.end());
  int precision = 0;
  for (; precision < kMaxPrecisionBits; ++precision) {
    if (static_cast<int>(0.5 + largest * (1 << (precision + 1))) >= (1 << kWeightBits)) break;
  }
  FixedTaps fixed{Taps<std::int16_t>(real.out, real.width), precision};
  fixed.taps.count = real.count;
  fixed.taps.index = real.index;
  for (std::size_t k = 0; k < real.weight.size(); ++k) {
    const double scaled = real.weight[k] * (1 << precision);
    fixed.taps.weight[k] = static_cast<std::int16_t>(static_cast<int>(scaled < 0 ? scaled - 0.5 : scaled + 0.5));
  }
  return fixed;
}

}  // namespace pluss::ai::detail::plane
