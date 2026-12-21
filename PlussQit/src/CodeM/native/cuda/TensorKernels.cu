#include "CodeM/native/cuda/TensorOps.h"

#include <vector>

#include "CodeM/core/Series.h"

#include "CodeM/core/Storage.h"
#include "CodeM/native/cuda/CUDARuntime.h"
#include "CodeM/native/cuda/Device.h"
#include "CodeM/native/cuda/ElementwiseOps.h"

#include <limits>

namespace pluss::codem::native::cuda {
namespace {

bool on_device_(const Series& s) {
  return s.platform() == Platform::CUDA && s.storage().location() == StorageLocation::CudaDevice;
}

// `s` cut to the extent of `index` in every dimension but `dim`, and to one element along `dim`: walked with `index`, it
// gives the start of the line along `dim` that each index element chooses from.
Series lines_(const Series& s, std::int64_t dim, const Series& index) {
  Series out = s;
  for (std::int64_t d = 0; d < s.dim(); ++d) out = out.slice(d, 0, d == dim ? 1 : index.sizes()[d]);
  return out;
}

// Raises unless every index is in [0, size). Waits for the GPU.
void check_indices_(const Series& index, std::int64_t size, const char* op) {
  Series bad = pluss::codem::factory::zeros({1}, ScalarType::Int32, Platform::CUDA);
  const auto step = device::walk<1>(index.sizes(), {&index});
  const std::int64_t* in = device::data<const std::int64_t>(index);
  std::int32_t* flag = device::data<std::int32_t>(bad);
  device::each(index.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    if (in[at[0]] < 0 || in[at[0]] >= size) flag[0] = 1;
  });
  synchronize();
  std::int32_t found = 0;
  PLUSS_CHECK(copy_device_to_host(&found, flag, sizeof(found)), std::string(op) + ": CUDA copy failed");
  PLUSS_CHECK(found == 0, std::string(op) + ": index out of range for a dimension of size " + std::to_string(size));
}

template <typename T>
void gather_(const Series& input, std::int64_t dim, const Series& index, Series& out) {
  const Series lines = lines_(input, dim, index);
  const auto step = device::walk<2>(index.sizes(), {&index, &lines});
  const std::int64_t along = input.strides()[dim];
  const std::int64_t* which = device::data<const std::int64_t>(index);
  const T* from = device::data<const T>(lines);
  T* to = device::data<T>(out);
  device::each(index.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[2];
    step.at(i, at);
    to[i] = from[at[1] + which[at[0]] * along];
  });
}

template <typename T>
void scatter_(Series& self, std::int64_t dim, const Series& index, const Series& src, bool add) {
  const Series lines = lines_(self, dim, index);
  Series values = src;
  for (std::int64_t d = 0; d < values.dim(); ++d) values = values.slice(d, 0, index.sizes()[d]);
  const auto step = device::walk<3>(index.sizes(), {&index, &values, &lines});
  const std::int64_t along = self.strides()[dim];
  const std::int64_t* which = device::data<const std::int64_t>(index);
  const T* from = device::data<const T>(values);
  T* to = device::data<T>(lines);
  if constexpr (std::is_floating_point_v<T> || std::is_same_v<T, std::int32_t> || std::is_same_v<T, std::int64_t> ||
                device::is_complex<T>::value) {
    if (add) {
      device::each(index.numel(), [=] __device__ (std::int64_t i) {
        std::int64_t at[3];
        step.at(i, at);
        device::add_atomic(to + at[2] + which[at[0]] * along, from[at[1]]);
      });
      return;
    }
  }
  // Where several elements are written to one place, the last one wins, as on the CPU: each place first records the
  // highest position that reaches it, then only that position writes.
  std::int64_t span = 1;
  for (std::int64_t d = 0; d < self.dim(); ++d) {
    const std::int64_t stride = self.strides()[d] < 0 ? -self.strides()[d] : self.strides()[d];
    span += (self.sizes()[d] - 1) * stride;
  }
  const std::int64_t delta = to - device::data<T>(self);
  const Series winners = pluss::codem::factory::empty(std::vector<std::int64_t>{span}, ScalarType::Int64, Platform::CUDA);
  unsigned long long* last = reinterpret_cast<unsigned long long*>(device::data<std::int64_t>(winners)) + delta;
  unsigned long long* first = reinterpret_cast<unsigned long long*>(device::data<std::int64_t>(winners));
  const auto higher = [=] __device__ (unsigned long long held, unsigned long long value) { return held < value ? value : held; };
  device::each(span, [=] __device__ (std::int64_t i) { first[i] = 0; });
  device::each(index.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[3];
    step.at(i, at);
    device::combine_atomic(last + at[2] + which[at[0]] * along, static_cast<unsigned long long>(i) + 1ull, higher);
  });
  device::each(index.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[3];
    step.at(i, at);
    const std::int64_t place = at[2] + which[at[0]] * along;
    if (last[place] == static_cast<unsigned long long>(i) + 1ull) to[place] = from[at[1]];
  });
}

// total / count; a signed integer mean rounds toward minus infinity, as the CPU kernel does.
template <typename T>
__device__ T mean_of_(T total, T count) {
  if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
    const T q = static_cast<T>(total / count);
    return (total % count != 0 && total < 0) ? static_cast<T>(q - 1) : q;
  } else {
    return static_cast<T>(total / count);
  }
}

template <typename T>
void scatter_reduce_(Series& self, std::int64_t dim, const Series& index, const Series& src, Reduce reduce,
                     bool include_self, bool has_initial, double initial) {
  const Series lines = lines_(self, dim, index);
  Series values = src;
  for (std::int64_t d = 0; d < values.dim(); ++d) {
    if (values.sizes()[d] != 1) values = values.slice(d, 0, index.sizes()[d]);
  }
  const auto step = device::walk<3>(index.sizes(), {&index, &values, &lines});
  const std::int64_t along = self.strides()[dim], size = self.sizes()[dim], n = self.numel();
  const std::int64_t* which = device::data<const std::int64_t>(index);
  const T* from = device::data<const T>(values);
  T* to = device::data<T>(self);
  T* base = device::data<T>(lines);

  const auto combine = [=] __device__ (T held, T value) -> T {
    switch (reduce) {
      case Reduce::Prod: return static_cast<T>(held * value);
      case Reduce::Max: return held < value ? value : held;
      case Reduce::Min: return value < held ? value : held;
      default: return static_cast<T>(held + value);
    }
  };
  const T neutral = reduce == Reduce::Prod ? T(1)
      : reduce == Reduce::Max             ? std::numeric_limits<T>::lowest()
      : reduce == Reduce::Min             ? std::numeric_limits<T>::max()
                                          : T(0);

  if (has_initial) {
    const T start = static_cast<T>(initial);
    device::each(n, [=] __device__ (std::int64_t i) { to[i] = include_self ? combine(start, to[i]) : start; });
  } else if (!include_self) {
    // Only the places something is scattered to start over; the rest keep what they held.
    device::each(index.numel(), [=] __device__ (std::int64_t i) {
      std::int64_t at[3];
      step.at(i, at);
      const std::int64_t k = which[at[0]] < 0 ? which[at[0]] + size : which[at[0]];
      base[at[2] + k * along] = neutral;
    });
  }

  // For a mean: how many values meet at each place.
  Series counted = pluss::codem::factory::full(self.sizes(), include_self ? 1.0 : 0.0, ScalarType::Int64, Platform::CUDA);
  const Series counted_lines = lines_(counted, dim, index);
  std::int64_t* count = device::data<std::int64_t>(counted_lines);
  std::int64_t* totals = device::data<std::int64_t>(counted);
  const auto count_step = device::walk<2>(index.sizes(), {&index, &counted_lines});
  const std::int64_t count_along = counted.strides()[dim];
  const bool mean = reduce == Reduce::Mean;

  device::each(index.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[3];
    step.at(i, at);
    const std::int64_t k = which[at[0]] < 0 ? which[at[0]] + size : which[at[0]];
    device::combine_atomic(base + at[2] + k * along, from[at[1]], combine);
    if (mean) {
      std::int64_t where[2];
      count_step.at(i, where);
      device::add_atomic(count + where[1] + k * count_along, std::int64_t{1});
    }
  });
  if (mean) {
    device::each(n, [=] __device__ (std::int64_t i) {
      to[i] = mean_of_(to[i], static_cast<T>(totals[i] > 1 ? totals[i] : 1));
    });
  }
}

template <typename T>
void draw_(const Series& cdf, const Series& u, Series& out) {
  const T* sums = device::data<const T>(cdf);
  const T* at = device::data<const T>(u);
  std::int64_t* to = device::data<std::int64_t>(out);
  const std::int64_t n = cdf.sizes()[1], draws = out.sizes()[1];
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    const T* row = sums + (i / draws) * n;
    const T total = row[n - 1];
    T target = at[i] * total;
    std::int64_t low = 0, high = n - 1;
    while (low < high) {
      const std::int64_t middle = (low + high) / 2;
      // Past `target`, or holding the whole total (should rounding have put `target` there).
      if (row[middle] > target || row[middle] == total) high = middle;
      else low = middle + 1;
    }
    to[i] = low;
  });
}

template <typename T>
void batched_matmul_(const Series& a, const Series& b, Series& out) {
  const T* left = device::data<const T>(a);
  const T* right = device::data<const T>(b);
  T* to = device::data<T>(out);
  const std::int64_t m = out.sizes()[1], n = out.sizes()[2], k = a.sizes()[2];
  const std::int64_t a_page = a.strides()[0], a_row = a.strides()[1], a_col = a.strides()[2];
  const std::int64_t b_page = b.strides()[0], b_row = b.strides()[1], b_col = b.strides()[2];
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    const std::int64_t page = i / (m * n), row = i / n % m, col = i % n;
    const T* x = left + page * a_page + row * a_row;
    const T* y = right + page * b_page + col * b_col;
    T sum = T(0);
    for (std::int64_t j = 0; j < k; ++j) sum = static_cast<T>(sum + x[j * a_col] * y[j * b_row]);
    to[i] = sum;
  });
}

} // namespace

bool run_scatter_reduce(Series& self, std::int64_t dim, const Series& index, const Series& src, Reduce reduce,
                        bool include_self, bool has_initial, double initial) {
  if (!on_device_(self) || !on_device_(index) || !on_device_(src) || !self.is_contiguous() || self.dim() == 0 ||
      index.dim() != self.dim() || src.dim() != self.dim() || index.scalar_type() != ScalarType::Int64 ||
      src.scalar_type() != self.scalar_type()) {
    return false;
  }
  const ScalarType type = self.scalar_type();
  if (type != ScalarType::Float32 && type != ScalarType::Float64 && type != ScalarType::Int32 &&
      type != ScalarType::Int64) {
    return false;
  }
  PLUSS_CHECK(!(reduce == Reduce::Mean && has_initial), "scatter_reduce_: mean with explicit initial is unsupported");
  if (dim < 0) dim += self.dim();
  PLUSS_CHECK(dim >= 0 && dim < self.dim(), "scatter_reduce: dim out of range");
  for (std::int64_t d = 0; d < self.dim(); ++d) {
    PLUSS_CHECK(d == dim || index.sizes()[d] <= self.sizes()[d], "scatter_reduce: index is larger than input");
  }
  if (index.numel() != 0) {
    const std::int64_t size = self.sizes()[dim];
    Series bad = pluss::codem::factory::zeros({1}, ScalarType::Int32, Platform::CUDA);
    const auto step = device::walk<1>(index.sizes(), {&index});
    const std::int64_t* which = device::data<const std::int64_t>(index);
    std::int32_t* flag = device::data<std::int32_t>(bad);
    device::each(index.numel(), [=] __device__ (std::int64_t i) {
      std::int64_t at[1];
      step.at(i, at);
      if (which[at[0]] < -size || which[at[0]] >= size) flag[0] = 1;
    });
    synchronize();
    std::int32_t found = 0;
    PLUSS_CHECK(copy_device_to_host(&found, flag, sizeof(found)), "scatter_reduce: CUDA copy failed");
    PLUSS_CHECK(found == 0, "scatter_reduce: index out of range");
  }
  if (type == ScalarType::Float32) scatter_reduce_<float>(self, dim, index, src, reduce, include_self, has_initial, initial);
  if (type == ScalarType::Float64) scatter_reduce_<double>(self, dim, index, src, reduce, include_self, has_initial, initial);
  if (type == ScalarType::Int32) scatter_reduce_<std::int32_t>(self, dim, index, src, reduce, include_self, has_initial, initial);
  if (type == ScalarType::Int64) scatter_reduce_<std::int64_t>(self, dim, index, src, reduce, include_self, has_initial, initial);
  return true;
}

bool run_draw(const Series& cdf, const Series& u, Series& out) {
  if (!on_device_(cdf) || !on_device_(u) || !on_device_(out) || !cdf.is_contiguous() || !u.is_contiguous() ||
      !out.is_contiguous() || cdf.scalar_type() != u.scalar_type() || out.scalar_type() != ScalarType::Int64) {
    return false;
  }
  if (cdf.scalar_type() == ScalarType::Float32) return draw_<float>(cdf, u, out), true;
  if (cdf.scalar_type() == ScalarType::Float64) return draw_<double>(cdf, u, out), true;
  return false;
}

bool run_batched_matmul(const Series& a, const Series& b, Series& out) {
  if (!on_device_(a) || !on_device_(b) || !on_device_(out) || !out.is_contiguous() || a.dim() != 3 || b.dim() != 3 ||
      a.scalar_type() != out.scalar_type() || b.scalar_type() != out.scalar_type() ||
      out.scalar_type() == ScalarType::Bool) {
    return false;
  }
  return device::with_type(out.scalar_type(), [&](auto tag) {
    if constexpr (!std::is_same_v<decltype(tag), bool>) batched_matmul_<decltype(tag)>(a, b, out);
  });
}

bool run_gather(const Series& input, std::int64_t dim, const Series& index, Series& out) {
  if (!on_device_(input) || !on_device_(index) || !on_device_(out) || !out.is_contiguous() || input.dim() == 0 ||
      index.dim() != input.dim() || index.scalar_type() != ScalarType::Int64 || out.scalar_type() != input.scalar_type()) {
    return false;
  }
  if (dim < 0) dim += input.dim();
  PLUSS_CHECK(dim >= 0 && dim < input.dim(), "gather: dim out of range");
  for (std::int64_t d = 0; d < input.dim(); ++d) {
    PLUSS_CHECK(d == dim || index.sizes()[d] <= input.sizes()[d], "gather: index is larger than input");
  }
  if (index.numel() == 0) return true;
  check_indices_(index, input.sizes()[dim], "gather");
  return device::with_item(input.scalar_type(), [&](auto tag) { gather_<decltype(tag)>(input, dim, index, out); });
}

bool run_scatter(Series& self, std::int64_t dim, const Series& index, const Series& src, bool add) {
  if (!on_device_(self) || !on_device_(index) || !on_device_(src) || self.dim() == 0 || index.dim() != self.dim() ||
      src.dim() != self.dim() || index.scalar_type() != ScalarType::Int64 || src.scalar_type() != self.scalar_type()) {
    return false;
  }
  const ScalarType type = self.scalar_type();
  const bool adds = type == ScalarType::Float32 || type == ScalarType::Float64 || type == ScalarType::Int32 ||
      type == ScalarType::Int64 || dtype_of(type).is_complex();
  if (add && !adds) return false;
  if (dim < 0) dim += self.dim();
  PLUSS_CHECK(dim >= 0 && dim < self.dim(), "scatter: dim out of range");
  for (std::int64_t d = 0; d < self.dim(); ++d) {
    PLUSS_CHECK(index.sizes()[d] <= src.sizes()[d] && (d == dim || index.sizes()[d] <= self.sizes()[d]),
                "scatter: index is larger than src or self");
  }
  if (index.numel() == 0) return true;
  check_indices_(index, self.sizes()[dim], "scatter");
  // Writing only moves elements; adding needs their type.
  if (!add) return device::with_item(type, [&](auto tag) { scatter_<decltype(tag)>(self, dim, index, src, false); });
  return device::with_complex(type, [&](auto tag) { scatter_<decltype(tag)>(self, dim, index, src, true); }) ||
      device::with_type(type, [&](auto tag) { scatter_<decltype(tag)>(self, dim, index, src, true); });
}

bool run_cat(std::span<const Series> parts, std::int64_t dim, Series& out) {
  if (!on_device_(out) || out.dim() == 0) return false;
  if (dim < 0) dim += out.dim();
  for (const Series& part : parts) {
    if (!on_device_(part) || part.dim() != out.dim() || part.scalar_type() != out.scalar_type()) return false;
  }
  std::int64_t offset = 0;
  for (const Series& part : parts) {
    Series place = out.slice(dim, offset, offset + part.sizes()[dim]);
    if (part.numel() > 0 && !run_copy(part, place)) return false;
    offset += part.sizes()[dim];
  }
  return true;
}

bool run_stack(std::span<const Series> parts, std::int64_t dim, Series& out) {
  if (!on_device_(out)) return false;
  if (dim < 0) dim += out.dim();
  for (const Series& part : parts) {
    if (!on_device_(part) || part.scalar_type() != out.scalar_type()) return false;
  }
  for (std::size_t i = 0; i < parts.size(); ++i) {
    Series place = out.select(dim, static_cast<std::int64_t>(i));
    if (parts[i].numel() > 0 && !run_copy(parts[i], place)) return false;
  }
  return true;
}

} // namespace pluss::codem::native::cuda
