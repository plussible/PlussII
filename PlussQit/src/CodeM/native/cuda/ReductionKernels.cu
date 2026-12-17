#include "CodeM/native/cuda/ReductionOps.h"

#include "CodeM/core/Storage.h"
#include "CodeM/native/cuda/Device.h"
#include "CodeM/native/cuda/ElementwiseOps.h"

#include <cmath>
#include <limits>
#include <vector>

namespace pluss::codem::native::cuda {
namespace {

constexpr std::int64_t kRun = 1024;  // elements one thread folds in a pass; longer lanes take another pass

enum class Fold { Sum, Prod, Max, Min, All, Any };

// What a fold starts from. Worked out on the host and handed to the kernel.
template <typename T>
T first_(Fold fold) {
  using Limits = std::numeric_limits<T>;
  switch (fold) {
    case Fold::Prod:
    case Fold::All:
      return T(1);
    case Fold::Max:
      return Limits::has_infinity ? static_cast<T>(-Limits::infinity()) : Limits::lowest();
    case Fold::Min:
      return Limits::has_infinity ? Limits::infinity() : Limits::max();
    default:
      return T(0);
  }
}

// Max and Min keep a NaN once they meet one, as the CPU reductions do.
template <typename T>
__device__ T join_(Fold fold, T so_far, T x) {
  switch (fold) {
    case Fold::Prod:
      return static_cast<T>(so_far * x);
    case Fold::Max:
      return x != x || x > so_far ? x : so_far;
    case Fold::Min:
      return x != x || x < so_far ? x : so_far;
    case Fold::All:
      return so_far && x;
    case Fold::Any:
      return so_far || x;
    default:
      return static_cast<T>(so_far + x);
  }
}

// Complex numbers only add up.
template <typename T>
__device__ device::Cx<T> join_(Fold, device::Cx<T> so_far, device::Cx<T> x) {
  return so_far + x;
}

// One lane per output element: where it starts, and how far apart its elements are.
struct Lanes {
  device::Strided<1> start;
  std::int64_t count = 1;
  std::int64_t length = 1;
  std::int64_t step = 1;
};

Lanes lanes_of(const Series& a, std::int64_t dim) {
  Lanes lanes;
  if (a.dim() == 0) return lanes;
  const std::int64_t d = dim < 0 ? dim + a.dim() : dim;
  lanes.length = a.sizes()[d];
  lanes.step = a.strides()[d];
  if (lanes.length == 0) {
    for (std::int64_t i = 0; i < a.dim(); ++i) lanes.count *= i == d ? 1 : a.sizes()[i];
    return lanes;
  }
  const Series first = a.select(d, 0);
  lanes.count = first.numel();
  lanes.start = device::walk<1>(first.sizes(), {&first});
  return lanes;
}

// out[lane] = the fold of that lane. `out` holds `lanes.count` elements.
template <typename T>
void fold_lanes_(Fold fold, const T* in, const Lanes& lanes, T* out) {
  const std::int64_t runs = lanes.length <= kRun ? 1 : (lanes.length + kRun - 1) / kRun;
  Series partial = pluss::series::undefined();
  T* to = out;
  if (runs > 1) {
    // wide enough for any element: 8 bytes, or 16 for complex ones
    const ScalarType holder = device::is_complex<T>::value ? ScalarType::Complex128 : ScalarType::Float64;
    partial = pluss::codem::factory::empty({lanes.count, runs}, holder, Platform::CUDA);
    to = device::data<T>(partial);
  }
  T start{};
  if constexpr (!device::is_complex<T>::value) start = first_<T>(fold);
  device::each(lanes.count * runs, [=] __device__ (std::int64_t i) {
    const std::int64_t lane = i / runs;
    std::int64_t base[1];
    lanes.start.at(lane, base);
    const std::int64_t from = (i % runs) * kRun;
    const std::int64_t until = runs == 1 ? lanes.length : from + kRun < lanes.length ? from + kRun : lanes.length;
    T total = start;
    for (std::int64_t j = from; j < until; ++j) total = join_(fold, total, in[base[0] + j * lanes.step]);
    to[i] = total;
  });
  if (runs > 1) {
    Lanes next;
    next.count = lanes.count;
    next.length = runs;
    next.step = 1;
    next.start.rank = 1;
    next.start.shape[0] = lanes.count;
    next.start.step[0][0] = runs;
    fold_lanes_<T>(fold, to, next, out);
  }
}

bool on_device_(const Series& s) {
  return s.platform() == Platform::CUDA && s.storage().location() == StorageLocation::CudaDevice;
}

// Every element as one lane: `a` itself when it is contiguous, else a copy of it.
Series flat_(const Series& a) {
  if (a.is_contiguous()) return a.view({a.numel()});
  Series copy = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), Platform::CUDA);
  run_copy(a, copy);
  return copy.view({copy.numel()});
}

template <typename T>
void reduce_(Fold fold, bool mean, const Series& a, std::int64_t dim, Series& out) {
  const Lanes lanes = lanes_of(a, dim);
  T* to = device::data<T>(out);
  fold_lanes_<T>(fold, device::data<const T>(a), lanes, to);
  if (mean) {
    const T length = static_cast<T>(lanes.length);
    device::each(lanes.count, [=] __device__ (std::int64_t i) { to[i] = to[i] / length; });
  }
}

bool numbers_(Fold fold, bool mean, const Series& a, std::int64_t dim, Series& out) {
  if (!on_device_(a) || !on_device_(out) || !out.is_contiguous() || a.scalar_type() != out.scalar_type()) return false;
  if (a.scalar_type() == ScalarType::Bool) return false;
  if (mean && a.scalar_type() != ScalarType::Float32 && a.scalar_type() != ScalarType::Float64) return false;
  if (fold == Fold::Sum && !mean && device::with_complex(a.scalar_type(), [&](auto tag) {
        using C = decltype(tag);
        fold_lanes_<C>(Fold::Sum, device::data<const C>(a), lanes_of(a, dim), device::data<C>(out));
      })) {
    return true;
  }
  return device::with_type(a.scalar_type(), [&](auto tag) { reduce_<decltype(tag)>(fold, mean, a, dim, out); });
}

bool numbers_(Fold fold, bool mean, const Series& a, Series& out) {
  return numbers_(fold, mean, flat_(a), 0, out);  // of nothing: the fold's identity (and NaN for a mean)
}

bool logical_(Fold fold, const Series& a, std::int64_t dim, Series& out) {
  if (!on_device_(a) || !on_device_(out) || !out.is_contiguous() || a.scalar_type() != ScalarType::Bool ||
      out.scalar_type() != ScalarType::Bool) {
    return false;
  }
  reduce_<bool>(fold, false, a, dim, out);
  return true;
}

// The position of the first largest (or smallest) element of each lane. A NaN beats every number.
template <typename T>
void arg_(bool largest, const Series& a, std::int64_t dim, Series& out) {
  const Lanes lanes = lanes_of(a, dim);
  const T* in = device::data<const T>(a);
  std::int64_t* to = device::data<std::int64_t>(out);
  device::each(lanes.count, [=] __device__ (std::int64_t lane) {
    std::int64_t base[1];
    lanes.start.at(lane, base);
    std::int64_t best = 0;
    T value = in[base[0]];
    for (std::int64_t j = 1; j < lanes.length && value == value; ++j) {
      const T x = in[base[0] + j * lanes.step];
      if (x != x || (largest ? x > value : x < value)) {
        value = x;
        best = j;
      }
    }
    to[lane] = best;
  });
}

bool positions_(bool largest, const Series& a, std::int64_t dim, Series& out) {
  if (!on_device_(a) || !on_device_(out) || !out.is_contiguous() || out.scalar_type() != ScalarType::Int64 ||
      (a.dim() > 0 && a.sizes()[dim < 0 ? dim + a.dim() : dim] == 0)) {
    return false;
  }
  if (a.scalar_type() == ScalarType::Bool) return false;
  return device::with_type(a.scalar_type(), [&](auto tag) { arg_<decltype(tag)>(largest, a, dim, out); });
}

} // namespace

bool run_sum_reduction(const Series& a, Series& out) noexcept { return numbers_(Fold::Sum, false, a, out); }
bool run_sum_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return numbers_(Fold::Sum, false, a, dim, out); }
bool run_prod_reduction(const Series& a, Series& out) noexcept { return numbers_(Fold::Prod, false, a, out); }
bool run_prod_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return numbers_(Fold::Prod, false, a, dim, out); }
bool run_mean_reduction(const Series& a, Series& out) noexcept { return numbers_(Fold::Sum, true, a, out); }
bool run_mean_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return numbers_(Fold::Sum, true, a, dim, out); }
bool run_amax_reduction(const Series& a, Series& out) noexcept { return numbers_(Fold::Max, false, a, out); }
bool run_amax_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return numbers_(Fold::Max, false, a, dim, out); }
bool run_amin_reduction(const Series& a, Series& out) noexcept { return numbers_(Fold::Min, false, a, out); }
bool run_amin_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return numbers_(Fold::Min, false, a, dim, out); }
bool run_all_reduction(const Series& a, Series& out) noexcept { return a.numel() > 0 && logical_(Fold::All, flat_(a), 0, out); }
bool run_all_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return logical_(Fold::All, a, dim, out); }
bool run_any_reduction(const Series& a, Series& out) noexcept { return a.numel() > 0 && logical_(Fold::Any, flat_(a), 0, out); }
bool run_any_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return logical_(Fold::Any, a, dim, out); }
bool run_argmax_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return positions_(true, a, dim, out); }
bool run_argmin_reduction(const Series& a, std::int64_t dim, Series& out) noexcept { return positions_(false, a, dim, out); }

} // namespace pluss::codem::native::cuda
