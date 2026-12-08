// The CPU passes. Along the last axis (inner == 1) each output value gathers its taps; along an earlier axis whole rows
// are accumulated, which the compiler can vectorise.

#include "axis_pass.h"

#include "plane.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <type_traits>

namespace pluss::ai::detail::plane::cpu {
namespace {

// Turns the accumulated value of one output element into the stored one.
template <class T>
struct Exact {
  using Value = T;
  using Sum = T;
  Sum start() const { return Sum(0); }
  T finish(Sum sum) const { return sum; }
};

struct Rounded {
  using Value = std::uint8_t;
  using Sum = std::int32_t;
  int precision;
  Sum start() const { return precision > 0 ? Sum(1) << (precision - 1) : Sum(0); }
  std::uint8_t finish(Sum sum) const { return static_cast<std::uint8_t>(std::clamp<Sum>(sum >> precision, 0, 255)); }
};

constexpr std::int32_t kTotals = 16;  // independent running sums: enough to fill the vector units

template <class W, class Store>
void run(const void* source, void* target, Axis axis, const Taps<W>& taps, Store store) {
  using T = typename Store::Value;
  using Sum = typename Store::Sum;
  const T* x = static_cast<const T*>(source);
  T* y = static_cast<T*>(target);
  if (axis.inner == 1) {
    msharp::parallel_for(0, axis.outer, grain_of(taps.out * taps.width), [&](std::int64_t from, std::int64_t to) {
      for (std::int64_t o = from; o < to; ++o) {
        const T* row = x + o * axis.in;
        T* out = y + o * taps.out;
        for (std::int64_t i = 0; i < taps.out; ++i) {
          const std::int32_t* index = taps.index.data() + i * taps.width;
          const W* weight = taps.weight.data() + i * taps.width;
          const std::int32_t count = taps.count[i];
          Sum sum = store.start();
          std::int32_t j = 0;
          // A long run of neighbours (global pooling, a wide filter) is added in several totals at once.
          if (count >= 2 * kTotals && index[count - 1] - index[0] == count - 1) {
            const T* run = row + index[0];
            Sum total[kTotals] = {};
            for (; j + kTotals <= count; j += kTotals) {
              for (std::int32_t t = 0; t < kTotals; ++t) total[t] += static_cast<Sum>(run[j + t]) * static_cast<Sum>(weight[j + t]);
            }
            for (std::int32_t t = 0; t < kTotals; ++t) sum += total[t];
          }
          for (; j < count; ++j) sum += static_cast<Sum>(row[index[j]]) * static_cast<Sum>(weight[j]);
          out[i] = store.finish(sum);
        }
      }
    });
    return;
  }
  msharp::parallel_for(0, axis.outer * taps.out, grain_of(axis.inner * taps.width), [&](std::int64_t from, std::int64_t to) {
    std::vector<Sum> sum(axis.inner);
    for (std::int64_t item = from; item < to; ++item) {
      const std::int64_t o = item / taps.out;
      const std::int64_t i = item % taps.out;
      std::fill(sum.begin(), sum.end(), store.start());
      for (std::int32_t j = 0; j < taps.count[i]; ++j) {
        const T* row = x + (o * axis.in + taps.index[i * taps.width + j]) * axis.inner;
        const Sum weight = static_cast<Sum>(taps.weight[i * taps.width + j]);
        for (std::int64_t k = 0; k < axis.inner; ++k) sum[k] += static_cast<Sum>(row[k]) * weight;
      }
      T* out = y + item * axis.inner;
      for (std::int64_t k = 0; k < axis.inner; ++k) out[k] = store.finish(sum[k]);
    }
  });
}

}  // namespace

template <>
void weigh<float>(const void* source, void* target, Axis axis, const Taps<float>& taps, int) {
  run(source, target, axis, taps, Exact<float>{});
}
template <>
void weigh<double>(const void* source, void* target, Axis axis, const Taps<double>& taps, int) {
  run(source, target, axis, taps, Exact<double>{});
}
template <>
void weigh<std::int16_t>(const void* source, void* target, Axis axis, const Taps<std::int16_t>& taps, int precision) {
  run(source, target, axis, taps, Rounded{precision});
}

void copy(const std::byte* source, std::byte* target, Axis axis, const Taps<float>& taps, std::size_t item,
          const std::byte* fill) {
  const std::size_t block = static_cast<std::size_t>(axis.inner) * item;
  if (axis.inner == 1) {
    const auto gather = [&](auto tag) {
      using T = decltype(tag);
      const T* x = reinterpret_cast<const T*>(source);
      T* y = reinterpret_cast<T*>(target);
      T held{};
      std::memcpy(&held, fill, sizeof(T));
      msharp::parallel_for(0, axis.outer, grain_of(taps.out), [&](std::int64_t from, std::int64_t to) {
        for (std::int64_t o = from; o < to; ++o) {
          for (std::int64_t i = 0; i < taps.out; ++i) {
            y[o * taps.out + i] = taps.count[i] ? x[o * axis.in + taps.index[i * taps.width]] : held;
          }
        }
      });
    };
    struct Wide { std::uint64_t low, high; };
    switch (item) {
      case 1: gather(std::uint8_t{}); break;
      case 2: gather(std::uint16_t{}); break;
      case 4: gather(std::uint32_t{}); break;
      case 8: gather(std::uint64_t{}); break;
      default: gather(Wide{}); break;
    }
    return;
  }
  msharp::parallel_for(0, axis.outer * taps.out, grain_of(axis.inner), [&](std::int64_t from, std::int64_t to) {
    for (std::int64_t line = from; line < to; ++line) {
      const std::int64_t o = line / taps.out;
      const std::int64_t i = line % taps.out;
      std::byte* out = target + static_cast<std::size_t>(line) * block;
      if (taps.count[i]) {
        std::memcpy(out, source + static_cast<std::size_t>(o * axis.in + taps.index[i * taps.width]) * block, block);
      } else {
        for (std::int64_t k = 0; k < axis.inner; ++k) std::memcpy(out + static_cast<std::size_t>(k) * item, fill, item);
      }
    }
  });
}

template <class T>
void max(const T* source, T* target, std::int32_t* arg, Axis axis, const Taps<float>& taps) {
  if (axis.inner == 1) {  // along the last axis: one running maximum per output, held in registers
    msharp::parallel_for(0, axis.outer, grain_of(taps.out * taps.width), [&](std::int64_t from, std::int64_t to) {
      for (std::int64_t o = from; o < to; ++o) {
        const T* row = source + o * axis.in;
        for (std::int64_t i = 0; i < taps.out; ++i) {
          const std::int32_t* index = taps.index.data() + i * taps.width;
          T best = -std::numeric_limits<T>::infinity();
          std::int32_t at = -1;
          if (taps.count[i] > 0) {
            at = index[0];
            best = row[at];
            for (std::int32_t j = 1; j < taps.count[i]; ++j) {
              const T value = row[index[j]];
              if (value > best || value != value) {
                best = value;
                at = index[j];
              }
            }
          }
          target[o * taps.out + i] = best;
          arg[o * taps.out + i] = at;
        }
      }
    });
    return;
  }
  msharp::parallel_for(0, axis.outer * taps.out, grain_of(axis.inner * taps.width), [&](std::int64_t from, std::int64_t to) {
    for (std::int64_t line = from; line < to; ++line) {
      const std::int64_t o = line / taps.out;
      const std::int64_t i = line % taps.out;
      const std::int32_t* index = taps.index.data() + i * taps.width;
      T* best = target + line * axis.inner;
      std::int32_t* at = arg + line * axis.inner;
      const T* rows = source + o * axis.in * axis.inner;
      if (taps.count[i] == 0) {
        std::fill(best, best + axis.inner, -std::numeric_limits<T>::infinity());
        std::fill(at, at + axis.inner, -1);
        continue;
      }
      for (std::int64_t k = 0; k < axis.inner; ++k) {
        best[k] = rows[index[0] * axis.inner + k];
        at[k] = index[0];
      }
      for (std::int32_t j = 1; j < taps.count[i]; ++j) {
        const T* row = rows + index[j] * axis.inner;
        for (std::int64_t k = 0; k < axis.inner; ++k) {
          const T value = row[k];
          if (value > best[k] || value != value) {
            best[k] = value;
            at[k] = index[j];
          }
        }
      }
    }
  });
}

template <class T>
void collect(const T* source, const std::int32_t* arg, T* target, Axis axis, const Taps<float>& back) {
  msharp::parallel_for(0, axis.outer * back.out, grain_of(axis.inner * back.width), [&](std::int64_t from, std::int64_t to) {
    for (std::int64_t line = from; line < to; ++line) {
      const std::int64_t o = line / back.out;
      const std::int32_t j = static_cast<std::int32_t>(line % back.out);
      T* out = target + line * axis.inner;
      std::fill(out, out + axis.inner, T(0));
      for (std::int32_t n = 0; n < back.count[j]; ++n) {
        const std::int64_t row = (o * axis.in + back.index[j * back.width + n]) * axis.inner;
        for (std::int64_t k = 0; k < axis.inner; ++k) {
          if (arg[row + k] == j) out[k] += source[row + k];
        }
      }
    }
  });
}

template void max<float>(const float*, float*, std::int32_t*, Axis, const Taps<float>&);
template void max<double>(const double*, double*, std::int32_t*, Axis, const Taps<float>&);
template void collect<float>(const float*, const std::int32_t*, float*, Axis, const Taps<float>&);
template void collect<double>(const double*, const std::int32_t*, double*, Axis, const Taps<float>&);

}  // namespace pluss::ai::detail::plane::cpu
