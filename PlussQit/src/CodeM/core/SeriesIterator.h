#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include <functional>

#include "CodeM/core/SeriesSlim.h"
#include "MSharp/Parallel.h"

#include <algorithm>

namespace pluss::codem {

// SeriesIterator for CPU.
// Features:
// - broadcasting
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
  // Keep the existing std::function ABI. Concrete callbacks can instead
  // inline the operation into contiguous, broadcast and strided inner loops.
  template<class Fn>
  void for_each_index(Fn&& fn) const {
    for_each_span_<false>([&](auto at,auto,auto a,auto b,auto o,auto n,auto,auto sa,auto sb,auto so) {
      if (sa==1 && sb==1 && so==1) {
        for (std::int64_t i=0;i<n;++i) fn(at+i,a+i,b+i,o+i);
      } else if (sa==1 && sb==0 && so==1) {
        for (std::int64_t i=0;i<n;++i) fn(at+i,a+i,b,o+i);
      } else if (sa==0 && sb==1 && so==1) {
        for (std::int64_t i=0;i<n;++i) fn(at+i,a,b+i,o+i);
      } else {
        for (std::int64_t i=0;i<n;++i) fn(at+i,a+i*sa,b+i*sb,o+i*so);
      }
    });
  }

  template<class Fn>
  void for_each_index_ternary(Fn&& fn) const {
    for_each_span_<true>([&](auto at,auto m,auto a,auto b,auto o,auto n,auto sm,auto sa,auto sb,auto so) {
      if (sm==1 && sa==1 && sb==1 && so==1) {
        for (std::int64_t i=0;i<n;++i) fn(at+i,m+i,a+i,b+i,o+i);
      } else {
        for (std::int64_t i=0;i<n;++i) fn(at+i,m+i*sm,a+i*sa,b+i*sb,o+i*so);
      }
    });
  }

  // The same traversal a run at a time, for kernels that write a contiguous output: fn(linear_index, a_offset,
  // b_offset, length, a_stride, b_stride) covers `length` elements along the innermost dimension, so that the kernel's
  // own loop over them can be vectorised. Long traversals are split between threads.
  template <class Fn>
  void for_each_run(Fn&& fn) const {
    for_each_span_<false>([&](auto at,auto,auto a,auto b,auto,auto n,auto,auto sa,auto sb,auto) {
      fn(at,a,b,n,sa,sb);
    },1<<16,1<<16);
  }
  void for_each_index_ternary(const std::function<void(std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t)>& fn) const;

private:
  // Compute rank-dependent offsets once per worker, then carry only at
  // row boundaries. The inline callback does no per-element index division.
  template<bool Masked,class Fn>
  void for_each_span_(Fn&& fn,std::int64_t threshold=1<<18,std::int64_t grain=1<<14) const {
    const std::int64_t total = numel();
    const std::size_t rank = shape_.size();
    if (total <= 0) return;
    if (rank == 0) {
      const std::int64_t z=0;
      fn(z,z,z,z,z,total,z,z,z,z);
      return;
    }
    const std::int64_t inner = shape_[rank - 1];
    const std::int64_t sa = a_strides_[rank - 1];
    const std::int64_t sb = b_strides_[rank - 1];
    const auto so=o_strides_.back();
    const auto sm=Masked ? m_strides_.back() : 0;
    auto body=[&](std::int64_t begin, std::int64_t end) {
      if (rank==1) {
        fn(begin,begin*sm,begin*sa,begin*sb,begin*so,end-begin,sm,sa,sb,so);
        return;
      }
      std::vector<std::int64_t> index(rank, 0);
      std::int64_t rest = begin;
      for (std::size_t d = rank; d-- > 0;) {
        index[d] = rest % shape_[d];
        rest /= shape_[d];
      }
      std::int64_t m=0, o=0;
      std::int64_t a = 0;
      std::int64_t b = 0;
      for (std::size_t d = 0; d < rank; ++d) {
        if constexpr (Masked) m+=index[d]*m_strides_[d];
        o+=index[d]*o_strides_[d];
        a += index[d] * a_strides_[d];
        b += index[d] * b_strides_[d];
      }
      for (std::int64_t at = begin; at < end;) {
        const std::int64_t length = std::min(end - at, inner - index[rank - 1]);
        fn(at,m,a,b,o,length,sm,sa,sb,so);
        if constexpr (Masked) m+=length*sm;
        o+=length*so;
        at += length;
        a += length * sa;
        b += length * sb;
        index[rank - 1] += length;
        // Carry into the outer dimensions.
        for (std::size_t d = rank - 1; d > 0 && index[d] == shape_[d]; --d) {
          if constexpr (Masked) m+=m_strides_[d-1]-shape_[d]*m_strides_[d];
          o+=o_strides_[d-1]-shape_[d]*o_strides_[d];
          a += a_strides_[d - 1] - shape_[d] * a_strides_[d];
          b += b_strides_[d - 1] - shape_[d] * b_strides_[d];
          index[d] = 0;
          ++index[d - 1];
        }
      }
    };
    if (total<threshold) body(0,total);
    else pluss::msharp::parallel_for(0,total,grain,body);
  }

public:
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
