// pluss::ai::pad. Every mode is a map from each position of the result to the input position it reads. On the CPU the two
// maps are applied in one sweep; elsewhere, and for the gradient, as one pass along each axis.

#include <pluss/ai/pad.h>

#include <pluss/exception.h>

#include "axis_pass.h"
#include "plane.h"

#include <cstring>
#include <memory>
#include <string>

namespace pluss::ai {
namespace {

using namespace detail::plane;

// Where each position of a padded dimension reads from; -1 where PadMode::Constant puts its value.
std::vector<std::int64_t> padded_sources(std::int64_t n, std::int64_t before, std::int64_t after, PadMode mode) {
  const std::int64_t length = n + before + after;
  PLUSS_CHECK(length > 0, "pluss::ai::pad: nothing would be left of a dimension of size " + std::to_string(n));
  // Circular padding wraps around what is left after the negative amounts have removed their rows or columns.
  const std::int64_t start = std::max<std::int64_t>(-before, 0);
  const std::int64_t kept = n - start - std::max<std::int64_t>(-after, 0);
  if (mode == PadMode::Reflect) {
    PLUSS_CHECK(before < n && after < n, "pluss::ai::pad: reflect padding must be smaller than the dimension (" +
                                             std::to_string(n) + ")");
  } else if (mode == PadMode::Circular) {
    PLUSS_CHECK(kept > 0 && before <= kept && after <= kept,
                "pluss::ai::pad: circular padding cannot be larger than what is left of the dimension (" +
                    std::to_string(n) + ")");
  } else if (mode == PadMode::Replicate) {
    PLUSS_CHECK(n > 0, "pluss::ai::pad: an empty dimension has no edge to replicate");
  }
  std::vector<std::int64_t> source(length);
  for (std::int64_t i = 0; i < length; ++i) {
    std::int64_t at = i - before;
    if (at < 0 || at >= n) {
      switch (mode) {
        case PadMode::Constant: at = -1; break;
        case PadMode::Replicate: at = at < 0 ? 0 : n - 1; break;
        case PadMode::Reflect: at = at < 0 ? -at : 2 * (n - 1) - at; break;
        case PadMode::Circular: break;
      }
    }
    if (mode == PadMode::Circular) at = start + ((i - std::max<std::int64_t>(before, 0)) % kept + kept) % kept;
    source[i] = at;
  }
  return source;
}

// A padding map as the taps of a pass: one tap of weight one, or none where the result takes the fill value.
template <class W>
Taps<W> map_taps(const std::vector<std::int64_t>& source) {
  Taps<W> taps(static_cast<std::int64_t>(source.size()), 1);
  for (std::size_t i = 0; i < source.size(); ++i) {
    if (source[i] >= 0) taps.add(static_cast<std::int64_t>(i), source[i], W(1));
  }
  return taps;
}

// The CPU sweep over both maps.
void pad_host(const Series& source, Series& output, std::int64_t planes, std::int64_t height_in, std::int64_t width_in,
              std::int64_t left, const std::vector<std::int64_t>& rows, const std::vector<std::int64_t>& columns) {
  const std::int64_t height = static_cast<std::int64_t>(rows.size());
  const std::int64_t width = static_cast<std::int64_t>(columns.size());
  const std::size_t item = static_cast<std::size_t>(source.itemsize());
  const std::byte* from = source.raw_data();
  std::byte* to = output.raw_data();
  // The run of columns that come straight from the input is copied in one piece.
  const std::int64_t first = std::max<std::int64_t>(left, 0);
  const std::int64_t last = std::max(first, std::min(width, left + width_in));
  msharp::parallel_for(0, planes * height, grain_of(width), [&](std::int64_t begin, std::int64_t end) {
    for (std::int64_t line = begin; line < end; ++line) {
      const std::int64_t row = rows[line % height];
      if (row < 0) continue;
      const std::byte* x = from + static_cast<std::size_t>((line / height * height_in + row) * width_in) * item;
      std::byte* y = to + static_cast<std::size_t>(line * width) * item;
      const auto one = [&](std::int64_t c) {
        if (columns[c] >= 0) std::memcpy(y + static_cast<std::size_t>(c) * item, x + static_cast<std::size_t>(columns[c]) * item, item);
      };
      for (std::int64_t c = 0; c < std::min(first, width); ++c) one(c);
      if (last > first) std::memcpy(y + static_cast<std::size_t>(first) * item, x + static_cast<std::size_t>(first - left) * item,
                                    static_cast<std::size_t>(last - first) * item);
      for (std::int64_t c = std::max<std::int64_t>(last, 0); c < width; ++c) one(c);
    }
  });
}

template <class T>
Series pad_gradient(const Series& arriving, const std::vector<std::int64_t>& shape_in, std::int64_t planes,
                    const std::vector<std::int64_t>& rows, const std::vector<std::int64_t>& columns,
                    ScalarType work) {
  const std::int64_t rank = static_cast<std::int64_t>(shape_in.size());
  const std::int64_t height_in = shape_in[rank - 2];
  const std::int64_t width_in = shape_in[rank - 1];
  const std::int64_t height = static_cast<std::int64_t>(rows.size());
  const std::int64_t width = static_cast<std::int64_t>(columns.size());
  const Series sensitivity = arriving.to(work).contiguous();
  std::vector<std::int64_t> shape = shape_in;
  shape[rank - 1] = width;
  Series middle = blank(shape, work, sensitivity.platform());
  weigh_axis(sensitivity, middle, {planes, height, width}, map_taps<T>(rows).transposed(height_in));
  Series gradient = blank(shape_in, work, sensitivity.platform());
  weigh_axis(middle, gradient, {planes * height_in, width, 1}, map_taps<T>(columns).transposed(width_in));
  return gradient;
}

}  // namespace

Series pad(const Series& input, std::array<std::int64_t, 4> padding, PadMode mode, double value) {
  PLUSS_CHECK(input.defined() && input.dim() >= 2, "pluss::ai::pad: expected at least two dimensions");
  std::vector<std::int64_t> shape = shape_of(input);
  const std::int64_t rank = static_cast<std::int64_t>(shape.size());
  const std::int64_t height_in = shape[rank - 2];
  const std::int64_t width_in = shape[rank - 1];
  std::int64_t planes = 1;
  for (std::int64_t d = 0; d + 2 < rank; ++d) planes *= shape[d];

  const auto [left, right, top, bottom] = padding;
  const std::vector<std::int64_t> rows = padded_sources(height_in, top, bottom, mode);
  const std::vector<std::int64_t> columns = padded_sources(width_in, left, right, mode);
  const std::int64_t height = static_cast<std::int64_t>(rows.size());
  const std::int64_t width = static_cast<std::int64_t>(columns.size());
  shape[rank - 2] = height;
  shape[rank - 1] = width;

  const ScalarType dtype = input.scalar_type();
  const ::pluss::Platform platform = input.platform();
  const Series source = input.contiguous();
  const bool filled = mode == PadMode::Constant;
  Series output = filled && input.is_cpu() ? ::pluss::codem::factory::full(shape, value, dtype) : blank(shape, dtype, platform);
  const std::int64_t items = planes * height * width;
  if (items > 0 && input.is_cpu()) {
    if (height_in > 0 && width_in > 0) pad_host(source, output, planes, height_in, width_in, left, rows, columns);
  } else if (items > 0 && platform == ::pluss::Platform::MPS) {
    const Series fill = ::pluss::codem::factory::full(std::vector<std::int64_t>{1}, filled ? value : 0.0, dtype);
    mps::copy_window(source, output, height_in, width_in, map_taps<float>(rows), map_taps<float>(columns), fill.raw_data());
  } else if (items > 0) {
    const Series fill = ::pluss::codem::factory::full(std::vector<std::int64_t>{1}, filled ? value : 0.0, dtype);
    std::vector<std::int64_t> across = shape;
    across[rank - 2] = height_in;
    Series middle = blank(across, dtype, platform);
    copy_axis(source, middle, {planes * height_in, width_in, 1}, map_taps<float>(columns), fill.raw_data());
    copy_axis(middle, output, {planes, height_in, width}, map_taps<float>(rows), fill.raw_data());
  }

  if (!tape::recording_enabled() || !tape::tracks_slope(input)) return output;
  auto link = std::make_shared<tape::SourceLink>();
  link->op_name = "pad";
  link->parents = {input};
  const std::vector<std::int64_t> shape_in = shape_of(input);
  link->propagate = [input, shape_in, planes, rows, columns, dtype](const Series& arriving) {
    const ScalarType work = dtype == ScalarType::Float64 ? ScalarType::Float64 : ScalarType::Float32;
    const Series gradient = work == ScalarType::Float64
                                ? pad_gradient<double>(arriving, shape_in, planes, rows, columns, work)
                                : pad_gradient<float>(arriving, shape_in, planes, rows, columns, work);
    tape::accumulate_sensitivity(input, gradient.to(dtype));
  };
  tape::bind_source_link(output, std::move(link));
  return output;
}

}  // namespace pluss::ai
