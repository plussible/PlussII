// 2-D convolution on the CPU. With several channels in and out of a group, the windows of the input are laid out as the
// columns of a matrix and the convolution is a BLAS matrix product, a band of output rows at a time. Where a group is
// only a few channels (depthwise), the matrices are too thin for that, and the kernel is slid over the planes directly.
// Both directions of both ways walk the same thing: for each place in the kernel, which output positions read which row
// of the input (for_taps).

#include "conv2d.h"

#include "plane.h"

#include "CodeM/native/cpu/BlasGemm.h"
#include "CodeM/native/cuda/CUDARuntime.h"

#include <algorithm>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

namespace pluss::ai::detail::conv {
namespace {

using namespace detail::plane;
namespace blas = ::pluss::codem::native::cpu::blas;
using ::pluss::msharp::parallel_for;

// A band of window columns is about this many values, so that it stays in cache beside the weights.
constexpr std::int64_t kBandValues = 1 << 17;
// Groups with at most this many (input channel, output channel) pairs are slid directly.
constexpr std::int64_t kDirectPairs = 4;

struct Frame {
  std::int64_t batch, groups, in_per_group, out_per_group;
  std::int64_t height, width, kernel_h, kernel_w, out_h, out_w;
  Geometry2d g;

  Frame(const Series& input, const Series& weight, const Geometry2d& geometry)
      : Frame(input.size(0), input.size(2), input.size(3), weight, geometry) {}

  Frame(std::int64_t samples, std::int64_t input_h, std::int64_t input_w, const Series& weight, const Geometry2d& geometry)
      : batch(samples),
        groups(geometry.groups),
        in_per_group(weight.size(1)),
        out_per_group(weight.size(0) / geometry.groups),
        height(input_h),
        width(input_w),
        kernel_h(weight.size(2)),
        kernel_w(weight.size(3)),
        out_h((height + 2 * geometry.padding[0] - geometry.dilation[0] * (kernel_h - 1) - 1) / geometry.stride[0] + 1),
        out_w((width + 2 * geometry.padding[1] - geometry.dilation[1] * (kernel_w - 1) - 1) / geometry.stride[1] + 1),
        g(geometry) {}

  std::int64_t window() const { return in_per_group * kernel_h * kernel_w; }  // rows of the column matrix
  bool direct() const { return in_per_group * out_per_group <= kDirectPairs; }
  std::int64_t band_rows() const { return std::max<std::int64_t>(1, kBandValues / std::max<std::int64_t>(1, window() * out_w)); }
  std::int64_t bands() const { return (out_h + band_rows() - 1) / band_rows(); }
  // Where plane `channel` of sample n starts.
  std::int64_t in_plane(std::int64_t n, std::int64_t channel) const {
    return (n * groups * in_per_group + channel) * height * width;
  }
  std::int64_t out_plane(std::int64_t n, std::int64_t channel) const {
    return (n * groups * out_per_group + channel) * out_h * out_w;
  }
};

// For output rows [from, to) and every place (i, j) of the kernel: row(kernel index, output row, input row, first, last,
// column), where output positions [first, last) of the row read input column `column + position * stride`, and input row
// -1 means the whole row falls in the padding.
template <class Row>
void for_taps(const Frame& f, std::int64_t from, std::int64_t to, Row&& row) {
  const std::int64_t stride = f.g.stride[1];
  for (std::int64_t i = 0; i < f.kernel_h; ++i) {
    for (std::int64_t j = 0; j < f.kernel_w; ++j) {
      const std::int64_t column = j * f.g.dilation[1] - f.g.padding[1];
      const std::int64_t first = std::min(f.out_w, column >= 0 ? 0 : (-column + stride - 1) / stride);
      const std::int64_t last = std::max(first, column >= f.width ? 0 : std::min(f.out_w, (f.width - 1 - column) / stride + 1));
      for (std::int64_t y = from; y < to; ++y) {
        const std::int64_t source = y * f.g.stride[0] + i * f.g.dilation[0] - f.g.padding[0];
        row(i * f.kernel_w + j, y, source >= 0 && source < f.height ? source : -1, first, last, column);
      }
    }
  }
}

// planes [in_per_group, H, W] -> columns [window, rows * out_w] for output rows [from, from + rows).
template <class T>
void gather_windows(const Frame& f, const T* planes, T* columns, std::int64_t from, std::int64_t rows) {
  const std::int64_t length = rows * f.out_w;
  const std::int64_t stride = f.g.stride[1];
  for (std::int64_t c = 0; c < f.in_per_group; ++c) {
    const T* plane = planes + c * f.height * f.width;
    T* block = columns + c * f.kernel_h * f.kernel_w * length;
    for_taps(f, from, from + rows, [&](std::int64_t k, std::int64_t y, std::int64_t source, std::int64_t first,
                                       std::int64_t last, std::int64_t column) {
      T* out = block + k * length + (y - from) * f.out_w;
      if (source < 0) {
        std::fill_n(out, f.out_w, T(0));
        return;
      }
      const T* in = plane + source * f.width;
      std::fill_n(out, first, T(0));
      if (stride == 1) {
        std::copy_n(in + column + first, last - first, out + first);
      } else {
        for (std::int64_t x = first; x < last; ++x) out[x] = in[column + x * stride];
      }
      std::fill(out + last, out + f.out_w, T(0));
    });
  }
}

// The transpose of gather_windows: adds the columns back onto the planes.
template <class T>
void scatter_windows(const Frame& f, const T* columns, T* planes, std::int64_t from, std::int64_t rows) {
  const std::int64_t length = rows * f.out_w;
  const std::int64_t stride = f.g.stride[1];
  for (std::int64_t c = 0; c < f.in_per_group; ++c) {
    T* plane = planes + c * f.height * f.width;
    const T* block = columns + c * f.kernel_h * f.kernel_w * length;
    for_taps(f, from, from + rows, [&](std::int64_t k, std::int64_t y, std::int64_t source, std::int64_t first,
                                       std::int64_t last, std::int64_t column) {
      if (source < 0) return;
      const T* in = block + k * length + (y - from) * f.out_w;
      T* out = plane + source * f.width;
      for (std::int64_t x = first; x < last; ++x) out[column + x * stride] += in[x];
    });
  }
}

// c [m, n] = beta * c + op(a) [m, k] * op(b) [k, n], all row major.
template <class T>
void multiply(const T* a, bool transpose_a, const T* b, bool transpose_b, T* c, std::int64_t m, std::int64_t n,
              std::int64_t k, T beta) {
  if (blas::gemm(a, transpose_a, b, transpose_b, c, m, n, k, beta)) return;
  for (std::int64_t i = 0; i < m; ++i) {
    for (std::int64_t j = 0; j < n; ++j) {
      T sum = 0;
      for (std::int64_t p = 0; p < k; ++p) {
        sum += a[transpose_a ? p * m + i : i * k + p] * b[transpose_b ? j * k + p : p * n + j];
      }
      c[i * n + j] = (beta == T(0) ? T(0) : beta * c[i * n + j]) + sum;
    }
  }
}

// rows [from, from + rows) of `count` output planes <-> one block [count, rows * out_w].
template <class T>
void take_band(const Frame& f, const T* planes, T* band, std::int64_t count, std::int64_t from, std::int64_t rows) {
  for (std::int64_t c = 0; c < count; ++c) {
    std::copy_n(planes + c * f.out_h * f.out_w + from * f.out_w, rows * f.out_w, band + c * rows * f.out_w);
  }
}
template <class T>
void put_band(const Frame& f, const T* band, T* planes, std::int64_t count, std::int64_t from, std::int64_t rows) {
  for (std::int64_t c = 0; c < count; ++c) {
    std::copy_n(band + c * rows * f.out_w, rows * f.out_w, planes + c * f.out_h * f.out_w + from * f.out_w);
  }
}

template <class T>
void forward(const Frame& f, const T* input, const T* weight, const T* bias, T* output) {
  const std::int64_t area = f.out_h * f.out_w;
  const std::int64_t taps = f.kernel_h * f.kernel_w;
  const std::int64_t stride = f.g.stride[1];
  if (f.direct()) {
    const std::int64_t planes = f.batch * f.groups * f.out_per_group;
    parallel_for(0, planes, grain_of(area * f.in_per_group * taps), [&](std::int64_t first_plane, std::int64_t last_plane) {
      for (std::int64_t at = first_plane; at < last_plane; ++at) {
        const std::int64_t n = at / (f.groups * f.out_per_group);
        const std::int64_t channel = at % (f.groups * f.out_per_group);
        const std::int64_t group = channel / f.out_per_group;
        T* out = output + at * area;
        std::fill_n(out, area, bias ? bias[channel] : T(0));
        for (std::int64_t c = 0; c < f.in_per_group; ++c) {
          const T* plane = input + f.in_plane(n, group * f.in_per_group + c);
          const T* w = weight + (channel * f.in_per_group + c) * taps;
          for_taps(f, 0, f.out_h, [&](std::int64_t k, std::int64_t y, std::int64_t source, std::int64_t first,
                                      std::int64_t last, std::int64_t column) {
            if (source < 0) return;
            const T* in = plane + source * f.width;
            T* row = out + y * f.out_w;
            const T factor = w[k];
            if (stride == 1) {
              const T* from = in + column;
              for (std::int64_t x = first; x < last; ++x) row[x] += factor * from[x];
            } else {
              for (std::int64_t x = first; x < last; ++x) row[x] += factor * in[column + x * stride];
            }
          });
        }
      }
    });
    return;
  }

  const std::int64_t window = f.window();
  const std::int64_t bands = f.bands();
  const std::int64_t tasks = f.batch * f.groups * bands;
  parallel_for(0, tasks, grain_of(window * f.band_rows() * f.out_w * f.out_per_group),
               [&](std::int64_t first_task, std::int64_t last_task) {
    std::vector<T> columns(window * f.band_rows() * f.out_w);
    std::vector<T> band(bands > 1 ? f.out_per_group * f.band_rows() * f.out_w : 0);
    for (std::int64_t task = first_task; task < last_task; ++task) {
      const std::int64_t n = task / (f.groups * bands);
      const std::int64_t group = task / bands % f.groups;
      const std::int64_t from = task % bands * f.band_rows();
      const std::int64_t rows = std::min(f.band_rows(), f.out_h - from);
      const std::int64_t length = rows * f.out_w;
      gather_windows(f, input + f.in_plane(n, group * f.in_per_group), columns.data(), from, rows);
      T* out = output + f.out_plane(n, group * f.out_per_group);
      T* product = bands > 1 ? band.data() : out;
      multiply(weight + group * f.out_per_group * window, false, columns.data(), false, product, f.out_per_group,
               length, window, T(0));
      if (bands > 1) put_band(f, product, out, f.out_per_group, from, rows);
      if (bias) {
        for (std::int64_t c = 0; c < f.out_per_group; ++c) {
          T* row = out + c * area + from * f.out_w;
          const T add = bias[group * f.out_per_group + c];
          for (std::int64_t i = 0; i < length; ++i) row[i] += add;
        }
      }
    }
  });
}

// gradient [N,C,H,W], zeroed by the caller.
template <class T>
void backward_input(const Frame& f, const T* arriving, const T* weight, T* gradient) {
  const std::int64_t area = f.out_h * f.out_w;
  const std::int64_t taps = f.kernel_h * f.kernel_w;
  const std::int64_t stride = f.g.stride[1];
  if (f.direct()) {
    const std::int64_t planes = f.batch * f.groups * f.in_per_group;
    parallel_for(0, planes, grain_of(area * f.out_per_group * taps), [&](std::int64_t first_plane, std::int64_t last_plane) {
      for (std::int64_t at = first_plane; at < last_plane; ++at) {
        const std::int64_t n = at / (f.groups * f.in_per_group);
        const std::int64_t group = at % (f.groups * f.in_per_group) / f.in_per_group;
        const std::int64_t c = at % f.in_per_group;
        T* plane = gradient + at * f.height * f.width;
        for (std::int64_t o = 0; o < f.out_per_group; ++o) {
          const std::int64_t channel = group * f.out_per_group + o;
          const T* from_plane = arriving + f.out_plane(n, channel);
          const T* w = weight + (channel * f.in_per_group + c) * taps;
          for_taps(f, 0, f.out_h, [&](std::int64_t k, std::int64_t y, std::int64_t source, std::int64_t first,
                                      std::int64_t last, std::int64_t column) {
            if (source < 0) return;
            const T* row = from_plane + y * f.out_w;
            T* out = plane + source * f.width;
            const T factor = w[k];
            for (std::int64_t x = first; x < last; ++x) out[column + x * stride] += factor * row[x];
          });
        }
      }
    });
    return;
  }

  const std::int64_t window = f.window();
  // A task is one sample and group: the bands of a plane overlap in the input, so they are added one after another.
  parallel_for(0, f.batch * f.groups, grain_of(window * area * f.out_per_group),
               [&](std::int64_t first_task, std::int64_t last_task) {
    std::vector<T> columns(window * f.band_rows() * f.out_w);
    std::vector<T> band(f.out_per_group * f.band_rows() * f.out_w);
    for (std::int64_t task = first_task; task < last_task; ++task) {
      const std::int64_t n = task / f.groups;
      const std::int64_t group = task % f.groups;
      for (std::int64_t from = 0; from < f.out_h; from += f.band_rows()) {
        const std::int64_t rows = std::min(f.band_rows(), f.out_h - from);
        take_band(f, arriving + f.out_plane(n, group * f.out_per_group), band.data(), f.out_per_group, from, rows);
        multiply(weight + group * f.out_per_group * window, true, band.data(), false, columns.data(), window,
                 rows * f.out_w, f.out_per_group, T(0));
        scatter_windows(f, columns.data(), gradient + f.in_plane(n, group * f.in_per_group), from, rows);
      }
    }
  });
}

// gradient [O,C/groups,kh,kw], zeroed by the caller. The sum over samples and bands is split into a fixed number of
// parts, each with its own total, so that the result does not depend on which thread ran what.
template <class T>
void backward_weight(const Frame& f, const T* input, const T* arriving, T* gradient) {
  const std::int64_t taps = f.kernel_h * f.kernel_w;
  const std::int64_t stride = f.g.stride[1];
  const std::int64_t per_group = f.out_per_group * f.window();
  const std::int64_t steps = f.direct() ? f.batch : f.batch * f.bands();  // what is summed over, per group
  const std::int64_t parts = std::min<std::int64_t>(steps, std::max(1u, std::thread::hardware_concurrency()));
  std::vector<T> totals(f.groups * parts * per_group, T(0));
  parallel_for(0, f.groups * parts, 1, [&](std::int64_t first_task, std::int64_t last_task) {
    std::vector<T> columns(f.direct() ? 0 : f.window() * f.band_rows() * f.out_w);
    std::vector<T> band(f.direct() ? 0 : f.out_per_group * f.band_rows() * f.out_w);
    for (std::int64_t task = first_task; task < last_task; ++task) {
      const std::int64_t group = task / parts;
      const std::int64_t part = task % parts;
      T* total = totals.data() + task * per_group;
      for (std::int64_t step = part * steps / parts; step < (part + 1) * steps / parts; ++step) {
        if (f.direct()) {
          for (std::int64_t o = 0; o < f.out_per_group; ++o) {
            const T* out = arriving + f.out_plane(step, group * f.out_per_group + o);
            for (std::int64_t c = 0; c < f.in_per_group; ++c) {
              const T* plane = input + f.in_plane(step, group * f.in_per_group + c);
              T* sums = total + (o * f.in_per_group + c) * taps;
              for_taps(f, 0, f.out_h, [&](std::int64_t k, std::int64_t y, std::int64_t source, std::int64_t first,
                                          std::int64_t last, std::int64_t column) {
                if (source < 0) return;
                const T* in = plane + source * f.width;
                const T* row = out + y * f.out_w;
                T sum = 0;
                for (std::int64_t x = first; x < last; ++x) sum += row[x] * in[column + x * stride];
                sums[k] += sum;
              });
            }
          }
          continue;
        }
        const std::int64_t n = step / f.bands();
        const std::int64_t from = step % f.bands() * f.band_rows();
        const std::int64_t rows = std::min(f.band_rows(), f.out_h - from);
        gather_windows(f, input + f.in_plane(n, group * f.in_per_group), columns.data(), from, rows);
        take_band(f, arriving + f.out_plane(n, group * f.out_per_group), band.data(), f.out_per_group, from, rows);
        multiply(band.data(), false, columns.data(), true, total, f.out_per_group, f.window(), rows * f.out_w, T(1));
      }
    }
  });
  for (std::int64_t group = 0; group < f.groups; ++group) {
    T* out = gradient + group * per_group;
    for (std::int64_t part = 0; part < parts; ++part) {
      const T* total = totals.data() + (group * parts + part) * per_group;
      for (std::int64_t i = 0; i < per_group; ++i) out[i] += total[i];
    }
  }
}

template <class T>
const T* values(const Series& x) {
  return reinterpret_cast<const T*>(std::as_const(x).raw_data());
}
template <class T>
T* values_to_write(Series& x) {
  return reinterpret_cast<T*>(x.raw_data());
}

template <class T>
Series run(const Series& input, const Series& weight, const Series& bias, const Geometry2d& geometry) {
  const Series x = input.contiguous();
  const Series w = weight.contiguous();
  const Series b = bias.defined() ? bias.contiguous() : bias;
  const Frame f(x, w, geometry);
  const ScalarType dtype = x.scalar_type();
  Series output = blank({f.batch, f.groups * f.out_per_group, f.out_h, f.out_w}, dtype);
  if (output.numel() > 0) {
    forward(f, values<T>(x), values<T>(w), b.defined() ? values<T>(b) : nullptr, values_to_write<T>(output));
  }

  const bool recording = tape::recording_enabled() &&
                         (tape::tracks_slope(input) || tape::tracks_slope(weight) ||
                          (bias.defined() && tape::tracks_slope(bias)));
  if (!recording) return output;
  auto link = std::make_shared<tape::SourceLink>();
  link->op_name = "conv2d";
  link->parents = {input, weight};
  if (bias.defined()) link->parents.push_back(bias);
  link->propagate = [input, weight, bias, x, w, f, dtype](const Series& arriving) {
    const Series from = arriving.to(dtype).contiguous();
    if (tape::tracks_slope(input)) {
      Series gradient = ::pluss::codem::factory::zeros(shape_of(x), dtype, ::pluss::Platform::CPU);
      backward_input(f, values<T>(from), values<T>(w), values_to_write<T>(gradient));
      tape::accumulate_sensitivity(input, gradient);
    }
    if (tape::tracks_slope(weight)) {
      Series gradient = ::pluss::codem::factory::zeros(shape_of(w), dtype, ::pluss::Platform::CPU);
      backward_weight(f, values<T>(x), values<T>(from), values_to_write<T>(gradient));
      tape::accumulate_sensitivity(weight, gradient);
    }
    if (bias.defined() && tape::tracks_slope(bias)) {
      tape::accumulate_sensitivity(bias, from.sum(0).sum(1).sum(1));
    }
  };
  tape::bind_source_link(output, std::move(link));
  return output;
}

// The transpose is the convolution's gradient to its input, so the convolution is its gradient in turn.
template <class T>
Series run_transpose(const Series& input, const Series& weight, std::array<std::int64_t, 2> size,
                     const Geometry2d& geometry) {
  const Series x = input.contiguous();
  const Series w = weight.contiguous();
  const Frame f(x.size(0), size[0], size[1], w, geometry);
  const ScalarType dtype = x.scalar_type();
  Series output = ::pluss::codem::factory::zeros({f.batch, f.groups * f.in_per_group, f.height, f.width}, dtype,
                                                 ::pluss::Platform::CPU);
  if (output.numel() > 0 && x.numel() > 0) backward_input(f, values<T>(x), values<T>(w), values_to_write<T>(output));

  const bool recording = tape::recording_enabled() && (tape::tracks_slope(input) || tape::tracks_slope(weight));
  if (!recording) return output;
  auto link = std::make_shared<tape::SourceLink>();
  link->op_name = "conv_transpose2d";
  link->parents = {input, weight};
  link->propagate = [input, weight, x, w, f, dtype](const Series& arriving) {
    const Series from = arriving.to(dtype).contiguous();
    if (tape::tracks_slope(input)) {
      Series gradient = blank(shape_of(x), dtype);
      forward(f, values<T>(from), values<T>(w), static_cast<const T*>(nullptr), values_to_write<T>(gradient));
      tape::accumulate_sensitivity(input, gradient);
    }
    if (tape::tracks_slope(weight)) {
      Series gradient = ::pluss::codem::factory::zeros(shape_of(w), dtype, ::pluss::Platform::CPU);
      backward_weight(f, values<T>(from), values<T>(x), values_to_write<T>(gradient));
      tape::accumulate_sensitivity(weight, gradient);
    }
  };
  tape::bind_source_link(output, std::move(link));
  return output;
}

}  // namespace

Series cpu_conv_transpose2d(const Series& input, const Series& weight, std::array<std::int64_t, 2> size,
                            const Geometry2d& geometry) {
  return input.scalar_type() == ScalarType::Float64 ? run_transpose<double>(input, weight, size, geometry)
                                                    : run_transpose<float>(input, weight, size, geometry);
}

// Every input value times every weight it feeds, by one matrix product per group, then added into the places those
// products land. Series operations only, so it runs where its inputs are and has their gradients.
Series matrix_conv_transpose2d(const Series& input, const Series& weight, std::array<std::int64_t, 2> size,
                               const Geometry2d& geometry) {
  const std::int64_t batch = input.size(0), groups = geometry.groups;
  const std::int64_t height = input.size(2), width = input.size(3), cells = height * width;
  const std::int64_t channels = input.size(1) / groups, outputs = weight.size(1);
  const std::int64_t rows = weight.size(2), columns = weight.size(3), taps = rows * columns;
  const auto config = ::pluss::Config{}.with_dtype(ScalarType::Int64).with_platform(input.platform());
  const auto count = [&](std::int64_t n) { return ::pluss::series::arange(0, static_cast<double>(n), 1, config); };

  // Where the product of tap (r, c) and input cell (h, w) goes, laid out [r, c, h, w]. One place past the end of the
  // plane takes whatever the padding cuts off.
  const Series down = count(height).view({1, 1, height, 1}) * geometry.stride[0] - geometry.padding[0] +
                      count(rows).view({rows, 1, 1, 1}) * geometry.dilation[0];
  const Series across = count(width).view({1, 1, 1, width}) * geometry.stride[1] - geometry.padding[1] +
                        count(columns).view({1, columns, 1, 1}) * geometry.dilation[1];
  const Series inside = down.ge(0).logical_and(down.lt(size[0])).logical_and(across.ge(0).logical_and(across.lt(size[1])));
  const std::int64_t plane = size[0] * size[1];
  const Series places = ::pluss::series::where(inside, down * size[1] + across, ::pluss::series::full({}, plane, config));
  const Series index = places.view({1, 1, taps * cells}).expand({batch, outputs, taps * cells}).contiguous();

  std::vector<Series> out;
  for (std::int64_t g = 0; g < groups; ++g) {
    const Series values = input.slice(1, g * channels, (g + 1) * channels).reshape({batch, channels, cells});
    const Series filters = weight.slice(0, g * channels, (g + 1) * channels)
                               .permute({1, 2, 3, 0})
                               .reshape({outputs * taps, channels});
    const Series products = filters.view({1, outputs * taps, channels})
                                .expand({batch, outputs * taps, channels})
                                .contiguous()
                                .matmul(values)
                                .reshape({batch, outputs, taps * cells});
    const Series empty = ::pluss::series::zeros({batch, outputs, plane + 1}, config.with_dtype(input.scalar_type()));
    out.push_back(empty.scatter_add(2, index, products).slice(2, 0, plane).reshape({batch, outputs, size[0], size[1]}));
  }
  return out.size() == 1 ? out.front() : ::pluss::series::unite(out, 1);
}

Series cpu_conv2d(const Series& input, const Series& weight, const Series& bias, const Geometry2d& geometry) {
  return input.scalar_type() == ScalarType::Float64 ? run<double>(input, weight, bias, geometry)
                                                    : run<float>(input, weight, bias, geometry);
}

}  // namespace pluss::ai::detail::conv
