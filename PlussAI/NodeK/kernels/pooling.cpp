// Pooling. A 2-D window is separable, so each kind is a pass along the width and one along the height: averages are
// weighted passes (as in resampling), maxima remember which position they came from so that the gradient can go back
// there. Taking the first maximum in each pass gives the first of the 2-D window in row-major order, as torch does.

#include <pluss/ai/pooling.h>

#include <pluss/exception.h>

#include "axis_pass.h"
#include "plane.h"

#include <memory>
#include <string>

namespace pluss::ai {
namespace {

using namespace detail::plane;

// The window of output position i along an axis: positions first, first + step, ... (count of them), of which those
// inside the input are read; `divisor` is what an average divides by.
struct Window {
  std::int64_t first = 0;
  std::int64_t count = 0;
  std::int64_t step = 1;
  std::int64_t divisor = 1;
};

using Windows = std::vector<Window>;

Windows sliding(std::int64_t in, const PoolOptions& o, int axis, const std::string& name) {
  const std::int64_t kernel = o.kernel[axis];
  const std::int64_t stride = o.stride[axis] ? o.stride[axis] : kernel;
  const std::int64_t pad = o.padding[axis];
  const std::int64_t dilation = o.dilation[axis];
  PLUSS_CHECK(kernel > 0 && stride > 0 && dilation > 0, name + ": kernel, stride and dilation must be positive");
  const std::int64_t span = dilation * (kernel - 1) + 1;
  if (o.same) {
    PLUSS_CHECK(pad == 0 && !o.ceil_mode, name + ": same chooses the padding and the output size itself");
    Windows windows((in + stride - 1) / stride);
    const std::int64_t extra = std::max<std::int64_t>((static_cast<std::int64_t>(windows.size()) - 1) * stride + span - in, 0);
    for (std::size_t i = 0; i < windows.size(); ++i) {
      const std::int64_t first = static_cast<std::int64_t>(i) * stride - extra / 2;
      std::int64_t inside = 0;
      for (std::int64_t j = 0; j < kernel; ++j) inside += first + j * dilation >= 0 && first + j * dilation < in;
      windows[i] = {first, kernel, dilation, std::max<std::int64_t>(inside, 1)};
    }
    return windows;
  }
  PLUSS_CHECK(pad >= 0 && 2 * pad <= span, name + ": padding must be non-negative and at most half the window");
  const std::int64_t room = in + 2 * pad - span;
  PLUSS_CHECK(room >= 0, name + ": the window is larger than the padded input");
  std::int64_t out = (room + (o.ceil_mode ? stride - 1 : 0)) / stride + 1;
  // A last window that would start in the right-hand padding is dropped.
  if (o.ceil_mode && (out - 1) * stride >= in + pad) --out;
  Windows windows(out);
  for (std::int64_t i = 0; i < out; ++i) {
    const std::int64_t first = i * stride - pad;
    const std::int64_t last = std::min(first + span, in + pad);
    const std::int64_t counted = o.count_include_pad ? last - first : std::min(last, in) - std::max<std::int64_t>(first, 0);
    windows[i] = {first, kernel, dilation, counted};
  }
  return windows;
}

Windows adaptive(std::int64_t in, std::int64_t out) {
  Windows windows(out);
  for (std::int64_t i = 0; i < out; ++i) {
    const std::int64_t first = i * in / out;
    const std::int64_t count = ((i + 1) * in + out - 1) / out - first;
    windows[i] = {first, count, 1, count};
  }
  return windows;
}

// The taps of one pass; every tap of window i weighs weight(window).
template <class T, class Weight>
std::shared_ptr<const Taps<T>> taps_of(std::int64_t in, const Windows& windows, Weight&& weight) {
  std::int64_t widest = 1;
  for (const Window& w : windows) widest = std::max(widest, std::min(w.count, in));
  auto taps = std::make_shared<Taps<T>>(static_cast<std::int64_t>(windows.size()), widest);
  for (std::size_t i = 0; i < windows.size(); ++i) {
    const Window& w = windows[i];
    for (std::int64_t j = 0; j < w.count; ++j) {
      const std::int64_t at = w.first + j * w.step;
      if (at >= 0 && at < in) taps->add(static_cast<std::int64_t>(i), at, weight(w));
    }
  }
  return taps;
}

template <class T>
Series average(const Series& input, const Windows& down, const Windows& across, std::optional<std::int64_t> divisor,
               const char* name) {
  const auto high = taps_of<T>(input.size(2), down, [&](const Window& w) {
    return T(1) / static_cast<T>(divisor ? *divisor : w.divisor);
  });
  const auto wide = taps_of<T>(input.size(3), across, [&](const Window& w) {
    return divisor ? T(1) : T(1) / static_cast<T>(w.divisor);
  });
  return weigh_plane(input, wide, high, name);
}

Series maximum(const Series& input, const Windows& down, const Windows& across, const char* name) {
  const std::vector<std::int64_t> shape = shape_of(input);
  const std::int64_t planes = shape[0] * shape[1];
  const std::int64_t height_in = shape[2];
  const std::int64_t width_in = shape[3];
  const auto one = [](const Window&) { return 1.0f; };
  const auto wide = taps_of<float>(width_in, across, one);
  const auto high = taps_of<float>(height_in, down, one);
  const std::int64_t height = high->out;
  const std::int64_t width = wide->out;
  const ScalarType dtype = input.scalar_type();
  const ::pluss::Platform platform = input.platform();

  const Series source = input.contiguous();
  const std::int64_t window = high->width * wide->width;
  if (platform == ::pluss::Platform::MPS && dtype == ScalarType::Float32 &&
      (window <= kOneThreadWindow || window >= kGroupedWindow)) {
    Series output = blank({shape[0], shape[1], height, width}, dtype, platform);
    Series at = blank({shape[0], shape[1], height, width}, ScalarType::Int32, platform);
    mps::max_window(source, output, at, height_in, width_in, *high, *wide, window >= kGroupedWindow);
    if (!tape::recording_enabled() || !tape::tracks_slope(input)) return output;
    auto link = std::make_shared<tape::SourceLink>();
    link->op_name = name;
    link->parents = {input};
    link->propagate = [input, shape, height_in, width_in, height, width, wide, high, at, dtype,
                       platform](const Series& arriving) {
      Series back = blank(shape, dtype, platform);
      mps::collect_window(arriving.to(dtype).contiguous(), at, back, height, width, high->transposed(height_in),
                          wide->transposed(width_in));
      tape::accumulate_sensitivity(input, back);
    };
    tape::bind_source_link(output, std::move(link));
    return output;
  }
  Series rows = blank({shape[0], shape[1], height_in, width}, dtype, platform);
  Series columns_at = blank({shape[0], shape[1], height_in, width}, ScalarType::Int32, platform);
  max_axis(source, rows, columns_at, {planes * height_in, width_in, 1}, *wide);
  Series output = blank({shape[0], shape[1], height, width}, dtype, platform);
  Series rows_at = blank({shape[0], shape[1], height, width}, ScalarType::Int32, platform);
  max_axis(rows, output, rows_at, {planes, height_in, width}, *high);

  if (!tape::recording_enabled() || !tape::tracks_slope(input)) return output;
  auto link = std::make_shared<tape::SourceLink>();
  link->op_name = name;
  link->parents = {input};
  link->propagate = [input, shape, planes, height_in, width_in, height, width, wide, high, rows_at, columns_at, dtype,
                     platform](const Series& arriving) {
    const Series gradient = arriving.to(dtype).contiguous();
    Series middle = blank({shape[0], shape[1], height_in, width}, dtype, platform);
    collect_axis(gradient, rows_at, middle, {planes, height, width}, high->transposed(height_in));
    Series back = blank(shape, dtype, platform);
    collect_axis(middle, columns_at, back, {planes * height_in, width, 1}, wide->transposed(width_in));
    tape::accumulate_sensitivity(input, back);
  };
  tape::bind_source_link(output, std::move(link));
  return output;
}

void check_input(const Series& input, const std::string& name) {
  PLUSS_CHECK(input.defined() && input.dim() == 4, name + ": expected input with shape [N,C,H,W]");
  PLUSS_CHECK(input.size(2) > 0 && input.size(3) > 0, name + ": the input has no pixels");
  PLUSS_CHECK(input.scalar_type() == ScalarType::Float32 || input.scalar_type() == ScalarType::Float64,
              name + ": expected Float32 or Float64 values");
}

Series averaged(const Series& input, const Windows& down, const Windows& across, std::optional<std::int64_t> divisor,
                const char* name) {
  return input.scalar_type() == ScalarType::Float32 ? average<float>(input, down, across, divisor, name)
                                                    : average<double>(input, down, across, divisor, name);
}

}  // namespace

Series max_pool2d(const Series& input, const PoolOptions& options) {
  const std::string name = "pluss::ai::max_pool2d";
  check_input(input, name);
  return maximum(input, sliding(input.size(2), options, 0, name), sliding(input.size(3), options, 1, name), "max_pool2d");
}

Series avg_pool2d(const Series& input, const PoolOptions& options) {
  const std::string name = "pluss::ai::avg_pool2d";
  check_input(input, name);
  PLUSS_CHECK(options.dilation[0] == 1 && options.dilation[1] == 1, name + ": dilation applies to max pooling only");
  PLUSS_CHECK(!options.divisor_override || *options.divisor_override != 0, name + ": divisor_override must not be zero");
  return averaged(input, sliding(input.size(2), options, 0, name), sliding(input.size(3), options, 1, name),
                  options.divisor_override, "avg_pool2d");
}

Series adaptive_pool2d(const Series& input, std::array<std::int64_t, 2> size, PoolKind kind) {
  const std::string name = "pluss::ai::adaptive_pool2d";
  check_input(input, name);
  PLUSS_CHECK(size[0] > 0 && size[1] > 0, name + ": the output size must be positive");
  const Windows down = adaptive(input.size(2), size[0]);
  const Windows across = adaptive(input.size(3), size[1]);
  if (kind == PoolKind::Max) return maximum(input, down, across, "adaptive_pool2d");
  return averaged(input, down, across, std::nullopt, "adaptive_pool2d");
}

}  // namespace pluss::ai
