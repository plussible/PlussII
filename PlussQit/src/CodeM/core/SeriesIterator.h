#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include <functional>

#include "CodeM/core/SeriesSlim.h"
#include "MSharp/Parallel.h"

#include <algorithm>

namespace pluss::codem {

// ATen-inspired SeriesIterator for CPU.
// Features:
// - broadcasting (torch-like)
// - expanded strides (0 for broadcast dims)
// - basic dimension coalescing for faster linear iteration
// - optional parallel for_each_index when numel is large
class SeriesIterator final {
public:
  static SeriesIterator binary(const Series& a, const Series& b, const Series& out);
  static SeriesIterator unary(const Series& a, const Series& out);
  static SeriesIterator ternary(const Series& m, const Series& a, const Series& b, const Series& out);

  std::span<const std::int64_t> shape() const noexcept { return shape_; }
  std::int64_t numel() const noexcept;

  const Series& m() const noexcept { return m_; }
  const Series& a() const noexcept { return a_; }
  const Series& b() const noexcept { return b_; }
  const Series& out() const noexcept { return out_; }

  void copy_out_from_in(const Series& in, Series& out) const;

  // Parallel or sequential index traversal. Callback receives:
  // (linear_index, a_offset_elems, b_offset_elems, out_offset_elems)
  void for_each_index(const std::function<void(std::int64_t, std::int64_t, std::int64_t, std::int64_t)>& fn) const;
  // The same traversal a run at a time, for kernels that write a contiguous output: fn(linear_index, a_offset,
  // b_offset, length, a_stride, b_stride) covers `length` elements along the innermost dimension, so that the kernel's
  // own loop over them can be vectorised. Long traversals are split between threads.
  template <class Fn>
  void for_each_run(Fn&& fn) const {
    constexpr std::int64_t kElementsPerBlock = 1 << 16;  // below this a block is not worth another thread
    const std::int64_t total = numel();
    const std::size_t rank = shape_.size();
    if (total <= 0) return;
    if (rank == 0) {
      fn(0, 0, 0, 1, 0, 0);
      return;
    }
    const std::int64_t inner = shape_[rank - 1];
    const std::int64_t sa = a_strides_[rank - 1];
    const std::int64_t sb = b_strides_[rank - 1];
    pluss::msharp::parallel_for(0, total, kElementsPerBlock, [&](std::int64_t begin, std::int64_t end) {
      std::vector<std::int64_t> index(rank, 0);
      std::int64_t rest = begin;
      for (std::size_t d = rank; d-- > 0;) {
        index[d] = rest % shape_[d];
        rest /= shape_[d];
      }
      std::int64_t a = 0;
      std::int64_t b = 0;
      for (std::size_t d = 0; d < rank; ++d) {
        a += index[d] * a_strides_[d];
        b += index[d] * b_strides_[d];
      }
      for (std::int64_t at = begin; at < end;) {
        const std::int64_t length = std::min(end - at, inner - index[rank - 1]);
        fn(at, a, b, length, sa, sb);
        at += length;
        a += length * sa;
        b += length * sb;
        index[rank - 1] += length;
        // Carry into the outer dimensions.
        for (std::size_t d = rank - 1; d > 0 && index[d] == shape_[d]; --d) {
          a += a_strides_[d - 1] - shape_[d] * a_strides_[d];
          b += b_strides_[d - 1] - shape_[d] * b_strides_[d];
          index[d] = 0;
          ++index[d - 1];
        }
      }
    });
  }
  // (linear_index, m_off, a_off, b_off, out_off)
  void for_each_index_ternary(const std::function<void(std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t)>& fn) const;

  static std::vector<std::int64_t> broadcast_shape(std::span<const std::int64_t> a,
                                                  std::span<const std::int64_t> b);

private:
  Series m_ = pluss::series::undefined();
  Series a_ = pluss::series::undefined();
  Series b_ = pluss::series::undefined();
  Series out_ = pluss::series::undefined();
  std::vector<std::int64_t> shape_;
  std::vector<std::int64_t> m_strides_, a_strides_, b_strides_, o_strides_; // in elements

  static std::vector<std::int64_t> expand_strides(std::span<const std::int64_t> sizes,
                                                  std::span<const std::int64_t> strides,
                                                  std::span<const std::int64_t> out_shape);

  void coalesce_dims(); // simple coalescing for contiguous-ish dims
};

} // namespace pluss::codem
