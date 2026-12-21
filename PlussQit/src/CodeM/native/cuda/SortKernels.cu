// Scans, and what is built on them or on order: selecting by a mask, sorting, the distinct values.
#include "CodeM/native/cuda/TensorOps.h"

#include "CodeM/core/Series.h"
#include "CodeM/core/Storage.h"
#include "CodeM/native/cuda/CUDARuntime.h"
#include "CodeM/native/cuda/Device.h"
#include "CodeM/native/cuda/ElementwiseOps.h"

#include <algorithm>
#include <vector>

namespace pluss::codem::native::cuda {
namespace {

constexpr std::int64_t kRun = 64;  // elements one thread scans in a pass (few enough that a long scan keeps the device busy)

bool on_device_(const Series& s) {
  return s.platform() == Platform::CUDA && s.storage().location() == StorageLocation::CudaDevice;
}

Series empty_(std::vector<std::int64_t> shape, ScalarType type) {
  return pluss::codem::factory::empty(shape, type, Platform::CUDA);
}

// to[lane][j] = from[lane][0] + ... + from[lane][j], or the product. Both are [lanes, length], dense.
template <typename T>
void scan_dense_(const T* from, T* to, std::int64_t lanes, std::int64_t length, bool product) {
  if (length == 0) return;
  const std::int64_t runs = (length + kRun - 1) / kRun;
  device::each(lanes * runs, [=] __device__ (std::int64_t i) {
    const std::int64_t lane = i / runs, first = (i % runs) * kRun;
    const std::int64_t last = first + kRun < length ? first + kRun : length;
    T total = from[lane * length + first];
    to[lane * length + first] = total;
    for (std::int64_t j = first + 1; j < last; ++j) {
      total = static_cast<T>(product ? total * from[lane * length + j] : total + from[lane * length + j]);
      to[lane * length + j] = total;
    }
  });
  if (runs == 1) return;
  // The scan of the runs' totals says what each later run has to start from.
  const Series totals = empty_({lanes, runs}, ScalarType::Float64);
  const Series before = empty_({lanes, runs}, ScalarType::Float64);
  T* ends = device::data<T>(totals);
  T* scanned = device::data<T>(before);
  device::each(lanes * runs, [=] __device__ (std::int64_t i) {
    const std::int64_t lane = i / runs, last = (i % runs + 1) * kRun;
    ends[i] = to[lane * length + (last < length ? last : length) - 1];
  });
  scan_dense_<T>(ends, scanned, lanes, runs, product);
  device::each(lanes * length, [=] __device__ (std::int64_t i) {
    const std::int64_t lane = i / length, run = i % length / kRun;
    if (run == 0) return;
    const T start = scanned[lane * runs + run - 1];
    to[i] = static_cast<T>(product ? start * to[i] : start + to[i]);
  });
}

// The lanes of `s` along `dim`: a walk to the first element of each, and the step between its elements.
struct Lanes {
  device::Strided<1> start;
  std::int64_t count = 1, length = 1, step = 0;
};

Lanes lanes_(const Series& s, std::int64_t dim) {
  Lanes out;
  if (s.dim() == 0) return out;
  out.length = s.sizes()[dim];
  out.step = s.strides()[dim];
  if (out.length == 0) {
    out.count = 0;
    return out;
  }
  const Series first = s.select(dim, 0);
  out.count = first.numel();
  out.start = device::walk<1>(first.sizes(), {&first});
  return out;
}

template <typename T>
void gather_lanes_(const Series& in, const Lanes& lanes, T* dense) {
  const T* from = device::data<const T>(in);
  device::each(lanes.count * lanes.length, [=] __device__ (std::int64_t i) {
    std::int64_t base[1];
    lanes.start.at(i / lanes.length, base);
    dense[i] = from[base[0] + i % lanes.length * lanes.step];
  });
}

template <typename T>
void spread_lanes_(const T* dense, const Lanes& lanes, Series& out) {
  T* to = device::data<T>(out);
  device::each(lanes.count * lanes.length, [=] __device__ (std::int64_t i) {
    std::int64_t base[1];
    lanes.start.at(i / lanes.length, base);
    to[base[0] + i % lanes.length * lanes.step] = dense[i];
  });
}

template <typename T>
void scan_(const Series& in, std::int64_t dim, bool product, Series& out) {
  const Lanes from = lanes_(in, dim);
  const Lanes to = lanes_(out, dim);
  if (from.count == 0) return;
  const Series dense = empty_({from.count, from.length}, in.scalar_type());
  const Series scanned = empty_({from.count, from.length}, in.scalar_type());
  gather_lanes_<T>(in, from, device::data<T>(dense));
  scan_dense_<T>(device::data<const T>(dense), device::data<T>(scanned), from.count, from.length, product);
  spread_lanes_<T>(device::data<const T>(scanned), to, out);
}

// The places in [0, mask.numel()) where `mask` (a contiguous Bool) holds, in order. Waits for the GPU to count them.
Series places_(const Series& mask) {
  const std::int64_t n = mask.numel();
  if (n == 0) return empty_({0}, ScalarType::Int64);
  const Series ones = empty_({n}, ScalarType::Int64);
  const Series upto = empty_({n}, ScalarType::Int64);
  const bool* holds = device::data<const bool>(mask);
  std::int64_t* one = device::data<std::int64_t>(ones);
  device::each(n, [=] __device__ (std::int64_t i) { one[i] = holds[i] ? 1 : 0; });
  std::int64_t* running = device::data<std::int64_t>(upto);
  scan_dense_<std::int64_t>(one, running, 1, n, false);
  synchronize();
  std::int64_t count = 0;
  PLUSS_CHECK(copy_device_to_host(&count, running + n - 1, sizeof(count)), "CUDA copy failed");
  const Series places = empty_({count}, ScalarType::Int64);
  std::int64_t* out = device::data<std::int64_t>(places);
  device::each(n, [=] __device__ (std::int64_t i) {
    if (holds[i]) out[running[i] - 1] = i;
  });
  return places;
}

// NaN above every number, so that it sorts last upwards and first downwards.
template <typename T>
__device__ bool before_(T a, T b, bool descending) {
  if (descending) {
    const T swap = a;
    a = b;
    b = swap;
  }
  return a < b || (b != b && a == a);
}

// One pass of a merge sort: neighbouring sorted pieces of `width` become one. Each thread finds how many of the left
// piece come before its place (the merge path), so every output element is written independently and equal values keep
// their order.
template <typename T>
void merge_pass_(const T* values, const std::int64_t* ids, T* out_values, std::int64_t* out_ids, std::int64_t lanes,
                 std::int64_t length, std::int64_t width, bool descending) {
  device::each(lanes * length, [=] __device__ (std::int64_t i) {
    const std::int64_t base = i / length * length, at = i % length;
    const std::int64_t start = at / (2 * width) * (2 * width);
    const std::int64_t middle = start + width < length ? start + width : length;
    const std::int64_t end = start + 2 * width < length ? start + 2 * width : length;
    const T* left = values + base + start;
    const T* right = values + base + middle;
    const std::int64_t lefts = middle - start, rights = end - middle, k = at - start;
    std::int64_t low = k > rights ? k - rights : 0, high = k < lefts ? k : lefts;
    while (low < high) {
      const std::int64_t mid = (low + high) / 2;
      if (before_(right[k - mid - 1], left[mid], descending)) {
        high = mid;
      } else {
        low = mid + 1;
      }
    }
    const std::int64_t l = low, r = k - low;
    const bool take_left = l < lefts && (r >= rights || !before_(right[r], left[l], descending));
    const std::int64_t from = base + (take_left ? start + l : middle + r);
    out_values[i] = values[from];
    out_ids[i] = ids[from];
  });
}

template <typename T>
void sort_(const Series& in, std::int64_t dim, bool descending, Series& values, Series& positions) {
  const Lanes from = lanes_(in, dim);
  const std::int64_t n = from.count * from.length;
  if (n == 0) return;
  Series value[2] = {empty_({n}, in.scalar_type()), empty_({n}, in.scalar_type())};
  Series id[2] = {empty_({n}, ScalarType::Int64), empty_({n}, ScalarType::Int64)};
  gather_lanes_<T>(in, from, device::data<T>(value[0]));
  std::int64_t* first = device::data<std::int64_t>(id[0]);
  const std::int64_t length = from.length;
  device::each(n, [=] __device__ (std::int64_t i) { first[i] = i % length; });
  int now = 0;
  for (std::int64_t width = 1; width < length; width *= 2, now ^= 1) {
    merge_pass_<T>(device::data<const T>(value[now]), device::data<const std::int64_t>(id[now]),
                   device::data<T>(value[now ^ 1]), device::data<std::int64_t>(id[now ^ 1]), from.count, length, width,
                   descending);
  }
  spread_lanes_<T>(device::data<const T>(value[now]), lanes_(values, dim), values);
  spread_lanes_<std::int64_t>(device::data<const std::int64_t>(id[now]), lanes_(positions, dim), positions);
}

// A complex number is NaN or infinite when either part is, and finite when both parts are.
template <typename C>
void complex_classify_(Classify what, const Series& in, Series& out) {
  const auto step = device::walk<1>(out.sizes(), {&in});
  const C* from = device::data<const C>(in);
  bool* to = device::data<bool>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    const C x = from[at[0]];
    const bool nan = isnan(x.re) || isnan(x.im);
    const bool inf = isinf(x.re) || isinf(x.im);
    to[i] = what == Classify::NaN ? nan : what == Classify::Inf ? inf : isfinite(x.re) && isfinite(x.im);
  });
}

template <typename T>
void classify_(Classify what, const Series& in, Series& out) {
  const auto step = device::walk<1>(out.sizes(), {&in});
  const T* from = device::data<const T>(in);
  bool* to = device::data<bool>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    const T x = from[at[0]];
    const bool nan = x != x;
    bool inf = false;
    if constexpr (std::is_floating_point_v<T>) inf = x - x != x - x && !nan;
    to[i] = what == Classify::NaN ? nan : what == Classify::Inf ? inf : !nan && !inf;
  });
}

// keep[i] = whether sorted[i] differs from the value before it. A function of its own: nvcc does not allow a device
// lambda inside a generic one.
template <typename T>
void mark_new_(const Series& sorted, bool* keep) {
  const T* x = device::data<const T>(sorted);
  device::each(sorted.numel(), [=] __device__ (std::int64_t i) { keep[i] = i == 0 || x[i] != x[i - 1]; });
}

// out[o][j][k] = in[o][n - 1 - j][k] for dense in and out, in one pass.
template <typename T>
void flip_dense_(const Series& in, Series& out, std::int64_t n, std::int64_t inner) {
  const T* from = device::data<const T>(in);
  T* to = device::data<T>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    const std::int64_t k = i % inner, j = i / inner % n, o = i / (inner * n);
    to[i] = from[(o * n + (n - 1 - j)) * inner + k];
  });
}

} // namespace

bool run_scan(const Series& in, std::int64_t dim, bool product, Series& out) {
  if (!on_device_(in) || !on_device_(out) || in.scalar_type() != out.scalar_type()) return false;
  if (dim < 0) dim += in.dim() == 0 ? 1 : in.dim();
  bool done = false;
  device::with_type(in.scalar_type(), [&](auto tag) {
    if constexpr (!std::is_same_v<decltype(tag), bool>) {
      scan_<decltype(tag)>(in, dim, product, out);
      done = true;
    }
  });
  return done;
}

bool run_flip(const Series& in, std::int64_t dim, Series& out) {
  if (!on_device_(in) || !on_device_(out) || in.scalar_type() != out.scalar_type()) return false;
  if (dim < 0) dim += in.dim();
  if (in.numel() == 0) return true;
  if (in.is_contiguous() && out.is_contiguous() && std::equal(in.sizes().begin(), in.sizes().end(), out.sizes().begin(), out.sizes().end())) {
    std::int64_t inner = 1;
    for (std::int64_t d = dim + 1; d < in.dim(); ++d) inner *= in.sizes()[d];
    const std::int64_t n = in.sizes()[dim];
    return device::with_item(in.scalar_type(), [&](auto tag) { flip_dense_<decltype(tag)>(in, out, n, inner); });
  }
  // The lines along `dim`, copied place by place in reverse.
  for (std::int64_t i = 0, n = in.sizes()[dim]; i < n; ++i) {
    Series place = out.select(dim, i);
    if (!run_copy(in.select(dim, n - 1 - i), place)) return false;
  }
  return true;
}

bool run_classify(Classify what, const Series& in, Series& out) {
  if (!on_device_(in) || !on_device_(out) || !out.is_contiguous() || out.scalar_type() != ScalarType::Bool) return false;
  if (dtype_of(in.scalar_type()).is_complex()) {
    return device::with_complex(in.scalar_type(), [&](auto tag) { complex_classify_<decltype(tag)>(what, in, out); });
  }
  return device::with_type(in.scalar_type(), [&](auto tag) { classify_<decltype(tag)>(what, in, out); });
}

Series run_masked_select(const Series& value, const Series& mask) {
  if (!on_device_(value) || !on_device_(mask) || mask.scalar_type() != ScalarType::Bool) {
    return pluss::series::undefined();
  }
  std::vector<std::int64_t> shape(value.sizes().begin(), value.sizes().end());
  if (!std::equal(shape.begin(), shape.end(), mask.sizes().begin(), mask.sizes().end())) {
    return pluss::series::undefined();
  }
  const Series places = places_(mask.contiguous());
  const Series flat = value.contiguous().reshape({value.numel()});
  Series out = empty_({places.numel()}, value.scalar_type());
  if (places.numel() > 0 && !run_gather(flat, 0, places, out)) return pluss::series::undefined();
  return out;
}

Series run_nonzero(const Series& in) {
  if (!on_device_(in) || in.dim() == 0 || in.dim() > device::kMaxRank) return pluss::series::undefined();
  Series mask = empty_(std::vector<std::int64_t>(in.sizes().begin(), in.sizes().end()), ScalarType::Bool);
  if (!run_cast(in, mask)) return pluss::series::undefined();
  const Series places = places_(mask);
  const std::int64_t count = places.numel(), rank = in.dim();
  const Series out = empty_({count, rank}, ScalarType::Int64);
  std::int64_t sizes[device::kMaxRank] = {};
  for (std::int64_t d = 0; d < rank; ++d) sizes[d] = in.sizes()[d];  // captured by value, as device lambdas may
  const std::int64_t* from = device::data<const std::int64_t>(places);
  std::int64_t* to = device::data<std::int64_t>(out);
  device::each(count, [=] __device__ (std::int64_t k) {
    std::int64_t rest = from[k];
    for (std::int64_t d = rank - 1; d >= 0; --d) {
      to[k * rank + d] = rest % sizes[d];
      rest /= sizes[d];
    }
  });
  return out;
}

std::pair<Series, Series> run_sort(const Series& in, std::int64_t dim, bool descending) {
  const std::pair<Series, Series> none{pluss::series::undefined(), pluss::series::undefined()};
  if (!on_device_(in) || in.dim() == 0) return none;
  if (dim < 0) dim += in.dim();
  const std::vector<std::int64_t> shape(in.sizes().begin(), in.sizes().end());
  Series values = empty_(shape, in.scalar_type());
  Series positions = empty_(shape, ScalarType::Int64);
  const bool done = device::with_type(
      in.scalar_type(), [&](auto tag) { sort_<decltype(tag)>(in, dim, descending, values, positions); });
  return done ? std::pair<Series, Series>{values, positions} : none;
}

Series run_unique(const Series& in) {
  if (!on_device_(in)) return pluss::series::undefined();
  const std::int64_t n = in.numel();
  if (n == 0) return empty_({0}, in.scalar_type());
  const Series sorted = run_sort(in.contiguous().reshape({n}), 0, false).first;
  if (!sorted.defined()) return pluss::series::undefined();
  const Series first = empty_({n}, ScalarType::Bool);
  bool* keep = device::data<bool>(first);
  device::with_type(in.scalar_type(), [&](auto tag) { mark_new_<decltype(tag)>(sorted, keep); });
  return run_masked_select(sorted, first);
}

} // namespace pluss::codem::native::cuda
