#include "CodeM/native/cpu/SoftmaxKernels.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/ScalarType.h"
#include "CodeM/core/SeriesIterator.h"
#include "MSharp/Parallel.h"
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
#include <Accelerate/Accelerate.h>
#endif

#include <cmath>
#include <algorithm>
#include <limits>
#include <type_traits>
#include <vector>

namespace pluss::codem::native::cpu {

static void check_softmax_dtype(const Series& a, const char* name) {
  PLUSS_CHECK(a.scalar_type() != ScalarType::Complex64 && a.scalar_type() != ScalarType::Complex128,
              std::string(name) + ": complex dtype not supported");
  // accept floating only
  const auto dt = a.scalar_type();
  const bool ok = (dt == ScalarType::Float64 || dt == ScalarType::Float32 || dt == ScalarType::Float16 || dt == ScalarType::BFloat16);
  PLUSS_CHECK(ok, std::string(name) + ": expects floating dtype");
}



#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
// Rows over the last dimension: vectorised max, shift, exp and sum per row, rows split over threads.
// A row whose maximum is not finite is left to the scalar code so its special values behave as before.
template <class T> struct RowVec;
template <> struct RowVec<float> {
  static void maxv(const float* a, float* m, std::int64_t n) { vDSP_maxv(a, 1, m, (vDSP_Length)n); }
  static void shift(const float* a, float s, float* o, std::int64_t n) { vDSP_vsadd(a, 1, &s, o, 1, (vDSP_Length)n); }
  static void expv(float* a, std::int64_t n) { int k = (int)n; vvexpf(a, a, &k); }
  static float sumv(const float* a, std::int64_t n) { float r; vDSP_sve(a, 1, &r, (vDSP_Length)n); return r; }
};
template <> struct RowVec<double> {
  static void maxv(const double* a, double* m, std::int64_t n) { vDSP_maxvD(a, 1, m, (vDSP_Length)n); }
  static void shift(const double* a, double s, double* o, std::int64_t n) { vDSP_vsaddD(a, 1, &s, o, 1, (vDSP_Length)n); }
  static void expv(double* a, std::int64_t n) { int k = (int)n; vvexp(a, a, &k); }
  static double sumv(const double* a, std::int64_t n) { double r; vDSP_sveD(a, 1, &r, (vDSP_Length)n); return r; }
};
// mode 0: softmax, 1: log_softmax, 2: logsumexp (one value per row in `out`)
template <class T>
static bool rows_fast_(const T* ap, T* op, std::int64_t outer, std::int64_t dsize, int mode) {
  if (dsize < 2 || dsize > (1LL << 30)) return false;
  auto body = [&](std::int64_t r0, std::int64_t r1) {
    std::vector<T> tmp((std::size_t)dsize);
    for (std::int64_t r = r0; r < r1; ++r) {
      const T* x = ap + r * dsize;
      T mx; RowVec<T>::maxv(x, &mx, dsize);
      if (!std::isfinite(mx)) {  // all -inf, +inf or NaN lanes: scalar rule
        T m2 = -std::numeric_limits<T>::infinity();
        for (std::int64_t d = 0; d < dsize; ++d) m2 = std::max(m2, x[d]);
        const T shift = (mode == 2 && std::isinf(m2)) ? T(0) : m2;  // logsumexp: an infinite maximum must not make inf - inf
        T sum = 0;
        for (std::int64_t d = 0; d < dsize; ++d) sum += std::exp(x[d] - shift);
        const T lse = shift + std::log(sum);
        if (mode == 2) op[r] = lse;
        else for (std::int64_t d = 0; d < dsize; ++d) op[r * dsize + d] = mode == 1 ? x[d] - lse : std::exp(x[d] - lse);
        continue;
      }
      RowVec<T>::shift(x, -mx, tmp.data(), dsize);
      RowVec<T>::expv(tmp.data(), dsize);
      const T lse = mx + std::log(RowVec<T>::sumv(tmp.data(), dsize));
      if (mode == 2) { op[r] = lse; continue; }
      T* o = op + r * dsize;
      RowVec<T>::shift(x, -lse, o, dsize);
      if (mode == 0) RowVec<T>::expv(o, dsize);
    }
  };
  const std::int64_t grain = std::max<std::int64_t>(1, (1LL << 15) / dsize);
  if (outer * dsize < (1LL << 16)) body(0, outer);
  else pluss::msharp::parallel_for(0, outer, grain, [&](std::int64_t r0, std::int64_t r1) { body(r0, r1); });
  return true;
}
#endif


#if !(defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1))
// Rows over the last dimension for builds without a platform vector library: each row is one maximum, one pass of exp
// and sum, one logarithm and one pass over the output; rows are split over threads.
// mode 0: softmax, 1: log_softmax, 2: logsumexp (one value per row in `op`). A row whose maximum is not finite takes
// the scalar rule, so infinite and NaN rows behave as in the scalar code.
template <class T>
static bool rows_fast_(const T* ap, T* op, std::int64_t outer, std::int64_t dsize, int mode) {
  if (dsize < 2 || dsize > (1LL << 30)) return false;
  auto body = [&](std::int64_t r0, std::int64_t r1) {
    std::vector<T> tmp((std::size_t)dsize);
    for (std::int64_t r = r0; r < r1; ++r) {
      const T* x = ap + r * dsize;
      T lane[8];
      for (int k = 0; k < 8; ++k) lane[k] = -std::numeric_limits<T>::infinity();
      std::int64_t d = 0;
      for (; d + 8 <= dsize; d += 8) {
        for (int k = 0; k < 8; ++k) lane[k] = x[d + k] > lane[k] ? x[d + k] : lane[k];
      }
      T mx = lane[0];
      for (int k = 1; k < 8; ++k) mx = lane[k] > mx ? lane[k] : mx;
      for (; d < dsize; ++d) mx = x[d] > mx ? x[d] : mx;
      T* o = (mode == 2) ? nullptr : op + r * dsize;
      T lse;
      if (!std::isfinite(mx)) {
        const T shift = (mode == 2 && std::isinf(mx)) ? T(0) : mx;  // logsumexp: an infinite maximum must not make inf - inf
        T sum = 0;
        for (std::int64_t i = 0; i < dsize; ++i) sum += std::exp(x[i] - shift);
        lse = shift + std::log(sum);
      } else {
        T sum = 0;
        for (std::int64_t i = 0; i < dsize; ++i) { tmp[(std::size_t)i] = std::exp(x[i] - mx); sum += tmp[(std::size_t)i]; }
        lse = mx + std::log(sum);
      }
      if (mode == 2) { op[r] = lse; continue; }
      if (mode == 1) {
        for (std::int64_t i = 0; i < dsize; ++i) o[i] = x[i] - lse;
      } else if (std::isfinite(mx)) {
        // exp(x - lse) = exp(x - mx) / sum: the exponentials are already in tmp
        const T inv = T(1) / std::exp(lse - mx);
        for (std::int64_t i = 0; i < dsize; ++i) o[i] = tmp[(std::size_t)i] * inv;
      } else {
        for (std::int64_t i = 0; i < dsize; ++i) o[i] = std::exp(x[i] - lse);
      }
    }
  };
  const std::int64_t grain = std::max<std::int64_t>(1, (1LL << 15) / dsize);
  if (outer * dsize < (1LL << 15)) body(0, outer);
  else pluss::msharp::parallel_for(0, outer, grain, [&](std::int64_t r0, std::int64_t r1) { body(r0, r1); });
  return true;
}
#endif

template <class T, class AccT>
static Series softmax_impl_contig(const Series& a, std::int64_t dim, bool is_log,
                                  AccT (*to_acc)(T), T (*from_acc)(AccT)) {
  auto aa = a.contiguous();
  const auto nd = (std::int64_t)aa.dim();
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "softmax: bad dim");

  Series out = pluss::codem::factory::empty(aa.sizes(), aa.scalar_type());

  std::int64_t outer = 1;
  for (std::int64_t i=0;i<dim;++i) outer *= aa.sizes()[i];
  const std::int64_t dsize = aa.sizes()[dim];
  std::int64_t inner = 1;
  for (std::int64_t i=dim+1;i<nd;++i) inner *= aa.sizes()[i];

  const T* ap = reinterpret_cast<const T*>(aa.raw_data());
  T* op = reinterpret_cast<T*>(out.raw_data());
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
  if constexpr (std::is_same_v<T, AccT> && (std::is_same_v<T, float> || std::is_same_v<T, double>)) {
    if (inner == 1 && rows_fast_<T>(ap, op, outer, dsize, is_log ? 1 : 0)) return out;
  }
#else
  if constexpr (std::is_same_v<T, AccT> && (std::is_same_v<T, float> || std::is_same_v<T, double>)) {
    if (inner == 1 && rows_fast_<T>(ap, op, outer, dsize, is_log ? 1 : 0)) return out;
  }
#endif

  for (std::int64_t o=0; o<outer; ++o) {
    for (std::int64_t in=0; in<inner; ++in) {
      AccT mx = -std::numeric_limits<AccT>::infinity();
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        mx = std::max(mx, to_acc(ap[idx]));
      }
      AccT sum = (AccT)0;
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        sum += std::exp(to_acc(ap[idx]) - mx);
      }
      const AccT lse = mx + std::log(sum);
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        const AccT x = to_acc(ap[idx]);
        const AccT v = is_log ? (x - lse) : std::exp(x - lse);
        op[idx] = from_acc(v);
      }
    }
  }
  return out;
}

static float to_acc_f32(float x){ return x; }
static float from_acc_f32(float x){ return x; }
static double to_acc_f64(double x){ return x; }
static double from_acc_f64(double x){ return x; }

template <class LoadF, class StoreF>
static Series softmax_impl(const Series& a, std::int64_t dim, bool is_log, LoadF&& load, StoreF&& store) {
  auto aa = a.contiguous();
  const auto nd = (std::int64_t)aa.dim();
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "softmax: bad dim");

  std::vector<std::int64_t> out_sizes(aa.sizes().begin(), aa.sizes().end());
  Series out = pluss::codem::factory::empty(out_sizes, aa.scalar_type());

  // We do a straightforward reduction over dim:
  // outer = product of sizes[0:dim), inner = product of sizes(dim+1:)
  std::int64_t outer = 1;
  for (std::int64_t i=0;i<dim;++i) outer *= aa.sizes()[i];
  const std::int64_t dsize = aa.sizes()[dim];
  std::int64_t inner = 1;
  for (std::int64_t i=dim+1;i<nd;++i) inner *= aa.sizes()[i];

  const auto* ap = reinterpret_cast<const std::byte*>(aa.raw_data());
  auto* op = reinterpret_cast<std::byte*>(out.raw_data());
  const auto item = aa.dtype().itemsize;

  // indexing: base = (o * dsize * inner + d * inner + in) * item
  for (std::int64_t o=0; o<outer; ++o) {
    for (std::int64_t in=0; in<inner; ++in) {
      // 1) max for numerical stability
      float mx = -std::numeric_limits<float>::infinity();
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        mx = std::max(mx, load(ap + idx*item));
      }
      // 2) sum exp
      float sum = 0.0f;
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        sum += std::exp(load(ap + idx*item) - mx);
      }
      const float lse = mx + std::log(sum);
      // 3) write outputs
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        const float x = load(ap + idx*item);
        const float v = is_log ? (x - lse) : std::exp(x - lse);
        store(op + idx*item, v);
      }
    }
  }
  return out;
}

static float load_f32(const std::byte* p) { return *reinterpret_cast<const float*>(p); }
static void store_f32(std::byte* p, float v) { *reinterpret_cast<float*>(p) = v; }

static float load_f16p(const std::byte* p) { return float16_to_float(*reinterpret_cast<const Float16*>(p)); }
static void store_f16p(std::byte* p, float v) { *reinterpret_cast<Float16*>(p) = float16_from_float(v); }

static float load_bf16p(const std::byte* p) { return bfloat16_to_float(*reinterpret_cast<const BFloat16*>(p)); }
static void store_bf16p(std::byte* p, float v) { *reinterpret_cast<BFloat16*>(p) = bfloat16_from_float(v); }

Series softmax(const Series& a, std::int64_t dim) {
  check_softmax_dtype(a, "softmax");
  switch (a.scalar_type()) {
    case ScalarType::Float32: return softmax_impl_contig<float,float>(a, dim, false, to_acc_f32, from_acc_f32);
    case ScalarType::Float64: return softmax_impl_contig<double,double>(a, dim, false, to_acc_f64, from_acc_f64);
    case ScalarType::Float16: return softmax_impl(a, dim, false, load_f16p, store_f16p);
    case ScalarType::BFloat16: return softmax_impl(a, dim, false, load_bf16p, store_bf16p);
    default: break;
  }
  throw_error("softmax: dtype not implemented");
}

Series log_softmax(const Series& a, std::int64_t dim) {
  check_softmax_dtype(a, "log_softmax");
  switch (a.scalar_type()) {
    case ScalarType::Float32: return softmax_impl_contig<float,float>(a, dim, true, to_acc_f32, from_acc_f32);
    case ScalarType::Float64: return softmax_impl_contig<double,double>(a, dim, true, to_acc_f64, from_acc_f64);
    case ScalarType::Float16: return softmax_impl(a, dim, true, load_f16p, store_f16p);
    case ScalarType::BFloat16: return softmax_impl(a, dim, true, load_bf16p, store_bf16p);
    default: break;
  }
  throw_error("log_softmax: dtype not implemented");
}

template <class T>
static void logsumexp_lanes_(const T* ap, T* op, std::int64_t outer, std::int64_t dsize, std::int64_t inner) {
  for (std::int64_t o = 0; o < outer; ++o) {
    for (std::int64_t in = 0; in < inner; ++in) {
      const T* lane = ap + o * dsize * inner + in;
      T mx = -std::numeric_limits<T>::infinity();
      for (std::int64_t d = 0; d < dsize; ++d) mx = std::max(mx, lane[d * inner]);
      const T shift = std::isinf(mx) ? T(0) : mx;  // an infinite maximum must not make inf - inf
      T sum = 0;
      for (std::int64_t d = 0; d < dsize; ++d) sum += std::exp(lane[d * inner] - shift);
      op[o * inner + in] = shift + std::log(sum);
    }
  }
}

Series logsumexp(const Series& a, std::int64_t dim, bool keepdim) {
  check_softmax_dtype(a, "logsumexp");
  auto aa = a.contiguous();
  const auto nd = (std::int64_t)aa.dim();
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "logsumexp: bad dim");

  std::vector<std::int64_t> out_sizes;
  out_sizes.reserve((std::size_t)nd - (keepdim?0:1));
  for (std::int64_t i=0;i<nd;++i) {
    if (i == dim) {
      if (keepdim) out_sizes.push_back(1);
    } else out_sizes.push_back(aa.sizes()[i]);
  }
  Series out = pluss::codem::factory::empty(out_sizes, aa.scalar_type());

  std::int64_t outer = 1;
  for (std::int64_t i=0;i<dim;++i) outer *= aa.sizes()[i];
  const std::int64_t dsize = aa.sizes()[dim];
  std::int64_t inner = 1;
  for (std::int64_t i=dim+1;i<nd;++i) inner *= aa.sizes()[i];

  const auto* ap = reinterpret_cast<const std::byte*>(aa.raw_data());
  auto* op = reinterpret_cast<std::byte*>(out.raw_data());
  const auto item = aa.dtype().itemsize;

  auto load = [&](const std::byte* p)->float {
    switch (aa.scalar_type()) {
      case ScalarType::Float32: return load_f32(p);
      case ScalarType::Float16: return load_f16p(p);
      case ScalarType::BFloat16: return load_bf16p(p);
      default: return 0.0f;
    }
  };
  auto store = [&](std::byte* p, float v) {
    switch (aa.scalar_type()) {
      case ScalarType::Float32: store_f32(p, v); break;
      case ScalarType::Float16: store_f16p(p, v); break;
      case ScalarType::BFloat16: store_bf16p(p, v); break;
      default: break;
    }
  };

#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
  if (inner == 1) {
    if (aa.scalar_type() == ScalarType::Float32 &&
        rows_fast_<float>(reinterpret_cast<const float*>(aa.raw_data()), reinterpret_cast<float*>(out.raw_data()), outer, dsize, 2)) return out;
    if (aa.scalar_type() == ScalarType::Float64 &&
        rows_fast_<double>(reinterpret_cast<const double*>(aa.raw_data()), reinterpret_cast<double*>(out.raw_data()), outer, dsize, 2)) return out;
  }
#else
  if (inner == 1) {
    if (aa.scalar_type() == ScalarType::Float32 &&
        rows_fast_<float>(reinterpret_cast<const float*>(aa.raw_data()), reinterpret_cast<float*>(out.raw_data()), outer, dsize, 2)) return out;
    if (aa.scalar_type() == ScalarType::Float64 &&
        rows_fast_<double>(reinterpret_cast<const double*>(aa.raw_data()), reinterpret_cast<double*>(out.raw_data()), outer, dsize, 2)) return out;
  }
#endif
  // Float64 is accumulated in double; the narrower types in float.
  if (aa.scalar_type() == ScalarType::Float64) {
    logsumexp_lanes_<double>(reinterpret_cast<const double*>(aa.raw_data()), reinterpret_cast<double*>(out.raw_data()),
                             outer, dsize, inner);
    return out;
  }
  // out indexing: if keepdim, out has same outer/inner structure; else dim removed.
  for (std::int64_t o=0; o<outer; ++o) {
    for (std::int64_t in=0; in<inner; ++in) {
      float mx = -std::numeric_limits<float>::infinity();
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        mx = std::max(mx, load(ap + idx*item));
      }
      const float shift = std::isinf(mx) ? 0.0f : mx;  // an infinite maximum must not make inf - inf
      float sum = 0.0f;
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        sum += std::exp(load(ap + idx*item) - shift);
      }
      store(op + (o * inner + in) * item, shift + std::log(sum));
    }
  }
  return out;
}

} // namespace pluss::codem::native::cpu
