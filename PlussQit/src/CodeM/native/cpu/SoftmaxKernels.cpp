#include "ExtremaSpan.h"
#include "NarrowMath.h"
#include "VectorMath.h"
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

// For max >= x, max-x fits the corresponding unsigned width even
// across the signed range. Convert the difference, never the original
// logits, so adjacent 64-bit values remain distinguishable.
Series shifted_integer_logits(const Series& input,const Series& maxima,std::int64_t dim) {
  auto out=pluss::codem::factory::empty(input.sizes(),ScalarType::Float32);
  const auto width=input.size(dim);
  std::int64_t inner=1;
  for (auto k=dim+1;k<input.dim();++k) inner*=input.size(k);
  auto* dst=reinterpret_cast<float*>(out.raw_data());
  auto run=[&]<class U>() {
    const auto* x=reinterpret_cast<const U*>(input.raw_data());
    const auto* mx=reinterpret_cast<const U*>(maxima.raw_data());
    pluss::msharp::parallel_for(0,maxima.numel(),std::max<std::int64_t>(1,32768/width),
      [&](auto first,auto last) {
        for (auto r=first;r<last;++r) {
          const auto base=(r/inner)*width*inner+r%inner;
          for (std::int64_t j=0;j<width;++j) {
            const auto at=base+j*inner;
            dst[at]=-static_cast<float>(mx[r]-x[at]);
          }
        }
      });
  };
  if (input.dtype().itemsize==8) run.template operator()<std::uint64_t>();
  else run.template operator()<std::uint32_t>();
  return out;
}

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
#endif

enum class RowOp { Softmax, LogSoftmax, LogSumExp };

// Keep the normalizer in shifted coordinates. Adding mx back before
// normalizing can round away log(sum), even for four identical logits.
template <class T>
static bool rows_fast_(const T* ap, T* op, std::int64_t outer, std::int64_t dsize, RowOp mode) {
  if (dsize < 2 || dsize > (1LL << 30)) return false;
  auto body = [&](std::int64_t r0, std::int64_t r1) {
    // Softmax can store the shifted exponentials directly in the output.
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
    std::vector<T> scratch(mode == RowOp::Softmax ? 0 : dsize);
#endif
    for (std::int64_t r = r0; r < r1; ++r) {
      const T* x = ap + r * dsize;
      T* out = mode == RowOp::LogSumExp ? op + r : op + r * dsize;
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
      T mx;
      RowVec<T>::maxv(x, &mx, dsize);
      if (!std::isfinite(mx)) {
        mx = -std::numeric_limits<T>::infinity();
        for (std::int64_t i = 0; i < dsize; ++i) mx = std::max(mx, x[i]);
      }
#else
      T mx;
      if (!extrema::reduce<true>(x,dsize,mx)) {
        T lane[8];
        for (int k = 0; k < 8; ++k) lane[k] = -std::numeric_limits<T>::infinity();
        std::int64_t d = 0;
        for (; d + 8 <= dsize; d += 8) {
          for (int k = 0; k < 8; ++k) lane[k] = x[d + k] > lane[k] ? x[d + k] : lane[k];
        }
        mx = lane[0];
        for (int k = 1; k < 8; ++k) mx = lane[k] > mx ? lane[k] : mx;
        for (; d < dsize; ++d) mx = x[d] > mx ? x[d] : mx;
      }
#endif
      // For logsumexp, avoid inf - inf. Softmax retains its NaN rule
      // for rows with +inf or with no finite logits.
      const T shift = mode == RowOp::LogSumExp && std::isinf(mx) ? T(0) : mx;
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
      T* tmp = mode == RowOp::Softmax ? out : scratch.data();
      RowVec<T>::shift(x, -shift, tmp, dsize);
      RowVec<T>::expv(tmp, dsize);
      const T sum = RowVec<T>::sumv(tmp, dsize);
#else
      // Only logsumexp has no output row to reuse. Bound scratch even for
      // very long rows. Finish reading the shifted values before normalization.
      constexpr std::int64_t tile=512;
      T scratch[tile];
      double lanes[8]{};
      for (std::int64_t base=0;base<dsize;base+=tile) {
        const auto count=std::min(tile,dsize-base);
        T* tmp=mode==RowOp::LogSumExp ? scratch : out+base;
        for (std::int64_t j=0;j<count;++j) tmp[j]=x[base+j]-shift;
        math_span::apply<math_span::Op::exp>(tmp,tmp,count);
        std::int64_t j=0;
        for (;j+8<=count;j+=8)
          for (int k=0;k<8;++k) lanes[k]+=tmp[j+k];
        for (;j<count;++j) lanes[0]+=tmp[j];
      }
      for (int step=4;step;step/=2)
        for (int j=0;j<step;++j) lanes[j]+=lanes[j+step];
      const T sum=static_cast<T>(lanes[0]);
#endif
      if (mode == RowOp::LogSumExp) {
        *out = shift + std::log(sum);
      } else if (mode == RowOp::LogSoftmax) {
        const T log_sum = std::log(sum);
        for (std::int64_t i = 0; i < dsize; ++i) out[i] = (x[i] - shift) - log_sum;
      } else {
        const T inv = T(1) / sum;
        for (std::int64_t i = 0; i < dsize; ++i) out[i] *= inv;
      }
    }
  };
  const std::int64_t grain = std::max<std::int64_t>(1, (1LL << 15) / dsize);
  if (outer * dsize < (1LL << 15)) body(0, outer);
  else pluss::msharp::parallel_for(0, outer, grain, body);
  return true;
}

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
  if constexpr (std::is_same_v<T, AccT> && (std::is_same_v<T, float> || std::is_same_v<T, double>)) {
    if (inner == 1 && rows_fast_<T>(ap, op, outer, dsize, is_log ? RowOp::LogSoftmax : RowOp::Softmax)) return out;
  }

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
      const AccT log_sum = is_log ? std::log(sum) : 0;
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        const AccT x = to_acc(ap[idx]);
        const AccT v = is_log ? (x - mx) - log_sum : std::exp(x - mx) / sum;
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

// Long rows use bounded tiles. Recompute exponentials for softmax rather
// than storing a full FP32 row or narrowing the numerator before division.
template<class T>
static void long_rows(const Series& a,Series& out,std::int64_t rows,std::int64_t width,bool logarithmic) {
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  auto* y=reinterpret_cast<T*>(out.raw_data());
  const auto convert=narrow::codec<T>();
  pluss::msharp::parallel_for(0,rows,1,[&](std::int64_t first,std::int64_t last) {
    constexpr int tile=512;
    alignas(64) float buf[tile];
    for (auto row=first;row<last;++row) {
      auto visit=[&](auto consume) {
        for (std::int64_t j=0;j<width;j+=tile) {
          const int n=int(std::min<std::int64_t>(tile,width-j));
          convert.decode(x+row*width+j,buf,n);
          consume(n,row*width+j);
        }
      };
      float mx=-std::numeric_limits<float>::infinity();
      visit([&](int n,auto) {
        for (int j=0;j<n;++j) mx=std::max(mx,buf[j]);
      });
      double lanes[8]{};
      visit([&](int n,auto) {
        for (int j=0;j<n;++j) buf[j]-=mx;
        math_span::apply<math_span::Op::exp>(buf,buf,n);
        for (int j=0;j<n;++j) lanes[j%8]+=buf[j];
      });
      double sum=0;
      for (double v:lanes) sum+=v;
      float factor=logarithmic ? float(std::log(sum)) : float(1/sum);
      visit([&](int n,auto offset) {
        for (int j=0;j<n;++j) buf[j]-=mx;
        if (logarithmic) {
          for (int j=0;j<n;++j) buf[j]-=factor;
        } else {
          math_span::apply<math_span::Op::exp>(buf,buf,n);
          for (int j=0;j<n;++j) buf[j]*=factor;
        }
        convert.encode(buf,y+offset,n);
      });
    }
  });
}

// Bound scratch per worker. Pack several short rows into one job, keeping
// the row reduction and normalization in FP32 until the final store.
template<class T>
static void narrow_rows(const Series& a,Series& out,std::int64_t rows,int width,bool logarithmic) {
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  auto* y=reinterpret_cast<T*>(out.raw_data());
  const auto convert=narrow::codec<T>();
  const int batch=std::max(1,2048/width);
  pluss::msharp::parallel_for(0,rows,std::max(1,32768/width),[&](std::int64_t first,std::int64_t last) {
    std::vector<float> scratch(2*batch*width);
    auto* input=scratch.data();
    auto* result=input+batch*width;
    for (auto r=first;r<last;r+=batch) {
      const int count=int(std::min<std::int64_t>(last-r,batch));
      convert.decode(x+r*width,input,count*width);
      rows_fast_(input,result,count,width,logarithmic ? RowOp::LogSoftmax : RowOp::Softmax);
      convert.encode(result,y+r*width,count*width);
    }
  });
}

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

  if (inner==1 && dsize>=2 && outer>0 &&
      std::fegetround()==FE_TONEAREST && dispatch::arithmetic().selected.route!=dispatch::Route::Baseline) {
    if (aa.scalar_type()==ScalarType::Float16) {
      if (dsize>8192) long_rows<Float16>(aa,out,outer,dsize,is_log);
      else narrow_rows<Float16>(aa,out,outer,int(dsize),is_log);
      return out;
    }
    if (aa.scalar_type()==ScalarType::BFloat16) {
      if (dsize>8192) long_rows<BFloat16>(aa,out,outer,dsize,is_log);
      else narrow_rows<BFloat16>(aa,out,outer,int(dsize),is_log);
      return out;
    }
  }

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
      const float log_sum = is_log ? std::log(sum) : 0;
      // 3) write outputs
      for (std::int64_t d=0; d<dsize; ++d) {
        const std::int64_t idx = (o * dsize * inner + d * inner + in);
        const float x = load(ap + idx*item);
        const float v = is_log ? (x - mx) - log_sum : std::exp(x - mx) / sum;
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

  if (inner == 1) {
    if (aa.scalar_type() == ScalarType::Float32 &&
        rows_fast_<float>(reinterpret_cast<const float*>(aa.raw_data()), reinterpret_cast<float*>(out.raw_data()), outer, dsize, RowOp::LogSumExp)) return out;
    if (aa.scalar_type() == ScalarType::Float64 &&
        rows_fast_<double>(reinterpret_cast<const double*>(aa.raw_data()), reinterpret_cast<double*>(out.raw_data()), outer, dsize, RowOp::LogSumExp)) return out;
  }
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
