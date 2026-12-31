#include "ExtremaSpan.h"
#include "NarrowMath.h"
#include "ComplexExtrema.h"
#include "AxisBlocks.h"
#include "CodeM/core/Float8.h"
#include <bit>
#include "CodeM/native/cpu/ReduceKernels.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/Complex.h"
#include "MSharp/Parallel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <type_traits>
#include <vector>
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
#include <Accelerate/Accelerate.h>
#endif

namespace pluss::codem::native::cpu {

static std::int64_t norm_dim(std::int64_t dim, std::int64_t nd) {
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "reduce: dim out of range");
  return dim;
}

static void shape_for_reduce(const Series& a, std::int64_t dim, std::vector<std::int64_t>& out_sizes,
                             std::int64_t& outer, std::int64_t& reduce, std::int64_t& inner) {
  const auto sz = a.sizes();
  const std::int64_t nd = (std::int64_t)sz.size();
  dim = norm_dim(dim, nd);
  out_sizes.clear();
  for (std::int64_t i=0;i<nd;++i) if (i!=dim) out_sizes.push_back(sz[(size_t)i]);
  outer = 1; for (std::int64_t i=0;i<dim;++i) outer *= sz[(size_t)i];
  reduce = sz[(size_t)dim];
  inner = 1; for (std::int64_t i=dim+1;i<nd;++i) inner *= sz[(size_t)i];
}

template <class AccT, class InT, class OutT, class Load, class Store, class Init, class Step>
static void reduce_dim_impl(const Series& a, std::int64_t dim, Series& out, Load load, Store store, Init init, Step step) {
  std::vector<std::int64_t> out_sz;
  std::int64_t outer, reduce, inner;
  shape_for_reduce(a, dim, out_sz, outer, reduce, inner);

  const InT* ap = reinterpret_cast<const InT*>(a.raw_data());
  OutT* op = reinterpret_cast<OutT*>(out.raw_data());

  axis_blocks(outer,reduce,inner,[&](auto base,auto dst,auto n) {
    if (n==1) {
      AccT acc=init();
      for (std::int64_t r=0;r<reduce;++r) acc=step(acc,load(ap[base+r*inner]));
      op[dst]=store(acc,reduce);
      return;
    }
    AccT lanes[axis_lanes];
    std::fill_n(lanes,n,init());
    for (std::int64_t r=0;r<reduce;++r) {
      const auto start=base+r*inner;
      for (std::int64_t j=0;j<n;++j) lanes[j]=step(lanes[j],load(ap[start+j]));
    }
    for (std::int64_t j=0;j<n;++j) op[dst+j]=store(lanes[j],reduce);
  });
}

static float load_f16(Float16 x){ return float16_to_float(x); }
static float load_bf16(BFloat16 x){ return bfloat16_to_float(x); }
static float load_f8e4m3fn(Float8E4M3FN x){ return float8e4m3fn_to_float(x); }
static float load_f8e5m2(Float8E5M2 x){ return float8e5m2_to_float(x); }
static Float16 store_f16(float x){ return float16_from_float(x); }
static BFloat16 store_bf16(float x){ return bfloat16_from_float(x); }
static Float8E4M3FN store_f8e4m3fn(float x){ return float8e4m3fn_from_float(x); }
static Float8E5M2 store_f8e5m2(float x){ return float8e5m2_from_float(x); }

// amax/amin on floating-point data must PROPAGATE NaN (NumPy / PyTorch
// convention): once any NaN is seen the reduction is NaN. std::max/std::min
// silently drop a NaN second argument, so wrap them. Once `acc` is NaN,
// std::max(NaN, x) / std::min(NaN, x) already keep it NaN, so only the
// NaN-second-argument case needs the guard.
template <class T>
static inline T nan_propagating_max(T acc, T x) {
  return std::isnan(x) ? x : std::max(acc, x);
}
template <class T>
static inline T nan_propagating_min(T acc, T x) {
  return std::isnan(x) ? x : std::min(acc, x);
}


// The largest or smallest of a run of floating-point numbers, NaN-propagating, written so the loop vectorizes (a compare and a select, and a flag
// for NaN, with no branch per element). A reduction over the last axis of a contiguous array (inner == 1) goes here: one long run is cut into
// blocks that the cores take, and many runs are shared among the cores, each run read in one pass.
template <class T, bool IsMax>
static inline T extremum_run_(const T* p, std::int64_t n) {
  if (n>=64) {
    const auto route=dispatch::arithmetic().selected.route;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    if (route==dispatch::Route::Avx2 || route==dispatch::Route::Avx512)
      return extrema::avx2<IsMax>(p,n);
#elif defined(__aarch64__)
    if (route==dispatch::Route::Neon || route==dispatch::Route::Accelerate)
      return extrema::neon<IsMax>(p,n);
#endif
  }
  T acc = IsMax ? -std::numeric_limits<T>::infinity() : std::numeric_limits<T>::infinity();
  bool saw_nan = false;
  std::int64_t i=0;
  // Independent accumulators remove the single dependency chain. Keep flags
  // per lane so a NaN can never disappear when a later finite value wins.
  if (n>=64) {
    constexpr int lanes=128/sizeof(T);
    T best[lanes];
    bool nan[lanes]{};
    std::fill_n(best,lanes,acc);
    for (;i+lanes<=n;i+=lanes) {
      for (int j=0;j<lanes;++j) {
        T x=p[i+j];
        nan[j] |= x!=x;
        if constexpr (IsMax) best[j]=x>best[j] ? x : best[j];
        else best[j]=x<best[j] ? x : best[j];
      }
    }
    for (int j=0;j<lanes;++j) {
      saw_nan |= nan[j];
      if constexpr (IsMax) acc=std::max(acc,best[j]);
      else acc=std::min(acc,best[j]);
    }
  }
  for (; i < n; ++i) {
    const T x = p[i];
    saw_nan |= (x != x);
    if constexpr (IsMax) acc = x > acc ? x : acc; else acc = x < acc ? x : acc;
  }
  // For zero ties the original reduction returns the first zero's sign.
  if (!saw_nan && acc==0 && n>=64)
    for (std::int64_t j=0;j<n;++j) if (p[j]==0) return p[j];
  return saw_nan ? std::numeric_limits<T>::quiet_NaN() : acc;
}

// Float8 and half encodings are monotone within each sign. Flip the sign
// bit for positives and complement negatives to compare as unsigned keys.
// NaNs propagate, and a zero tie takes the sign of the first zero.
template<class T, bool IsMax>
static T typed_extremum_(const T* p,std::int64_t n) {
  if constexpr (std::is_same_v<T,Complex64> || std::is_same_v<T,Complex128>) {
    return complex_extremum<T,IsMax>(p,n,1);
  } else if constexpr (std::is_floating_point_v<T>) {
    return extremum_run_<T,IsMax>(p,n);
  } else if constexpr (std::is_integral_v<T>) {
    T best=p[0];
    for (std::int64_t i=1;i<n;++i)
      best=IsMax ? std::max(best,p[i]) : std::min(best,p[i]);
    return best;
  } else {
    using U=decltype(T{}.x);
    constexpr unsigned sign=1u<<(8*sizeof(U)-1);
    constexpr unsigned mask=2*sign-1;
    constexpr unsigned limit=std::is_same_v<T,Float16> ? 0x7c00 :
                             std::is_same_v<T,BFloat16> ? 0x7f80 :
                             std::is_same_v<T,Float8E4M3FN> ? 0x7e : 0x7c;
    unsigned best=IsMax ? 0 : mask;
    unsigned largest=0;
    for (std::int64_t i=0;i<n;++i) {
      const unsigned bits=p[i].x;
      largest=std::max(largest,bits & (sign-1));
      const unsigned key=bits ^ (bits>=sign ? mask : sign);
      best=IsMax ? std::max(best,key) : std::min(best,key);
    }
    if (largest>limit) return T{static_cast<U>(sign-1)};
    const unsigned bits=best ^ (best>=sign ? sign : mask);
    if ((bits & (sign-1))==0)
      for (std::int64_t i=0;i<n;++i) if ((p[i].x & (sign-1))==0) return p[i];
    return T{static_cast<U>(bits)};
  }
}

template <class T, bool IsMax>
static bool extremum_last_axis_(const Series& a, std::int64_t dim, Series& out) {
  std::vector<std::int64_t> out_sz;
  std::int64_t outer, reduce, inner;
  shape_for_reduce(a, dim, out_sz, outer, reduce, inner);
  if (inner != 1 || reduce <= 0) return false;
  const T* ap = reinterpret_cast<const T*>(a.raw_data());
  T* op = reinterpret_cast<T*>(out.raw_data());
  constexpr std::int64_t kBlock = 1LL << 17;
  if (outer == 1) {
    if (reduce < 2 * kBlock) { op[0] = typed_extremum_<T, IsMax>(ap, reduce); return true; }
    const std::int64_t blocks = (reduce + kBlock - 1) / kBlock;
    std::vector<T> partial(static_cast<std::size_t>(blocks));
    pluss::msharp::parallel_for(0, blocks, 1, [&](std::int64_t b0, std::int64_t b1) {
      for (std::int64_t b = b0; b < b1; ++b) {
        const std::int64_t start = b * kBlock;
        partial[static_cast<std::size_t>(b)] = typed_extremum_<T, IsMax>(ap + start, std::min<std::int64_t>(kBlock, reduce - start));
      }
    });
    op[0] = typed_extremum_<T, IsMax>(partial.data(), blocks);
    return true;
  }
  const std::int64_t grain = std::max<std::int64_t>(1, kBlock / reduce);
  pluss::msharp::parallel_for(0, outer, grain, [&](std::int64_t o0, std::int64_t o1) {
    for (std::int64_t o = o0; o < o1; ++o) op[o] = typed_extremum_<T, IsMax>(ap + o * reduce, reduce);
  });
  return true;
}

template<class C,bool IsMax>
static void complex_extrema_dim(const Series& a,std::int64_t dim,Series& out) {
  if (extremum_last_axis_<C,IsMax>(a,dim,out)) return;
  std::vector<std::int64_t> shape;
  std::int64_t outer,width,inner;
  shape_for_reduce(a,dim,shape,outer,width,inner);
  PLUSS_CHECK(width>0,"complex extremum of empty dimension");
  const auto* x=reinterpret_cast<const C*>(a.raw_data());
  auto* y=reinterpret_cast<C*>(out.raw_data());
  pluss::msharp::parallel_for(0,outer*inner,std::max<std::int64_t>(1,32768/width),[&](auto first,auto end) {
    for (auto i=first;i<end;++i)
      y[i]=complex_extremum<C,IsMax>(x+(i/inner)*width*inner+i%inner,width,inner);
  });
}

// Fixed leaves and a pairwise merge independent of the worker count.
// The hot loops have independent double lanes even for FP32 input.
template<class Acc,class Run>
static Acc merge_leaves(std::int64_t n,Run run) {
  constexpr std::int64_t leaf = 32768;
  if (n <= leaf) return run(0,n);
  const auto count = 1+(n-1)/leaf;
  std::vector<Acc> parts(count);
  pluss::msharp::parallel_for(0,count,1,[&](auto begin,auto end) {
    for (auto i=begin;i<end;++i) parts[i]=run(i*leaf,std::min(n,(i+1)*leaf));
  });
  for (std::int64_t step=1;step<count;step*=2)
    for (std::int64_t i=0;i+step<count;i+=2*step) parts[i]+=parts[i+step];
  return parts[0];
}

template<class Acc=double, class F>
static Acc block_sum(std::int64_t n, F value) {
  auto run = [&](std::int64_t first, std::int64_t end) {
    Acc lane[8]{};
    for (; first+8 <= end; first+=8)
      for (int j=0;j<8;++j) lane[j] += value(first+j);
    for (; first<end; ++first) lane[0] += value(first);
    for (int step=4;step;step/=2)
      for (int j=0;j<step;++j) lane[j] += lane[j+step];
    return lane[0];
  };
  return merge_leaves<Acc>(n,run);
}

// Decode directly into a bounded tile with F16C, NEON or the portable
// codec. Preserve block_sum's eight binary64 chains and final merge order.
template<class T>
static double narrow_total(const T* p,std::int64_t n,std::int64_t stride=1) {
  if (stride!=1 || n<64) return block_sum(n,[&](auto i) {
    if constexpr (std::is_same_v<T,Float16>) return double(float16_to_float(p[i*stride]));
    else return double(bfloat16_to_float(p[i*stride]));
  });
  const auto decode=narrow::codec<T>().decode;
  return merge_leaves<double>(n,[&](auto first,std::int64_t end) {
    alignas(64) float tile[256];
    double lane[8]{};
    for (std::int64_t at=first;at<end;at+=256) {
      const int len=int(std::min<std::int64_t>(256,end-at));
      decode(p+at,tile,len);
      int i=0;
      for (;i+8<=len;i+=8)
        for (int j=0;j<8;++j) lane[j]+=double(tile[i+j]);
      for (;i<len;++i) lane[0]+=double(tile[i]);
    }
    for (int step=4;step;step/=2)
      for (int j=0;j<step;++j) lane[j]+=lane[j+step];
    return lane[0];
  });
}

// Compensate short runs and recover when a finite sum overflowed on the way
// to a representable mean. Scale by a power of two to avoid extra rounding.
template<class T>
static double precise_sum(const T* p, std::int64_t n, bool mean, int shift=0, std::int64_t stride=1) {
  double total=0, correction=0;
  bool positive=false, negative=false;
  for (std::int64_t i=0;i<n;++i) {
    const double x=shift ? std::ldexp(double(p[i*stride]),-shift) : double(p[i*stride]);
    if (!std::isfinite(x)) {
      if (std::isnan(x)) return x;
      positive |= x>0;
      negative |= x<0;
      continue;
    }
    const double next=total+x;
    if (!std::isfinite(next) && !shift)
      return precise_sum(p,n,mean,1+int(std::log2(double(n))),stride);
    correction += std::abs(total)>=std::abs(x) ? (total-next)+x : (x-next)+total;
    total=next;
  }
  if (positive && negative) return std::numeric_limits<double>::quiet_NaN();
  if (positive || negative) return positive ? INFINITY : -INFINITY;
  double result = total+correction;
  return std::ldexp(mean ? result/n : result,shift);
}

template<class T>
static double sum_real_fast_(const T* p, std::int64_t n, bool mean=false) {
  if (n==0) return mean ? std::numeric_limits<double>::quiet_NaN() : 0.;
  if (n<=64) return precise_sum(p,n,mean);
  double result;
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && PLUSS_HAS_ACCELERATE
  if constexpr (std::is_same_v<T,double>) {
    vDSP_sveD(p,1,&result,n);
  } else
#endif
  result=block_sum(n,[&](auto i){return double(p[i]);});
  if (!std::isfinite(result)) return precise_sum(p,n,mean);
  return mean ? result/n : result;
}

// Two passes without a widened input, centered Series or squared Series.
// Shift the origin before averaging to preserve small differences at large offsets.
template<class T>
static double moment(const T* p, std::int64_t n, bool unbiased, bool root) {
  if (n<=int(unbiased)) return std::numeric_limits<double>::quiet_NaN();
  const double origin=p[0];
  const double center=block_sum(n,[&](auto i){return double(p[i])-origin;})/n;
  const double ss=block_sum(n,[&](auto i){
    const double delta=(double(p[i])-origin)-center;
    return delta*delta;
  });
  const double denom=double(n-int(unbiased));
  if (std::isfinite(ss) && ss>=std::numeric_limits<double>::min()) {
    return root ? std::sqrt(ss)/std::sqrt(denom) : ss/denom;
  }
  // Avoid squaring extreme FP64 magnitudes before scaling.
  double scale=0;
  for (std::int64_t i=0;i<n;++i) {
    if (!std::isfinite(p[i])) return std::numeric_limits<double>::quiet_NaN();
    scale=std::max(scale,std::abs(double(p[i])));
  }
  if (!scale) return 0;
  const int exponent=std::ilogb(scale);
  auto scaled=[&](auto i){return std::ldexp(double(p[i]),-exponent);};
  const double mu=block_sum(n,scaled)/n;
  const double v=block_sum(n,[&](auto i){double d=scaled(i)-mu;return d*d;})/denom;
  return root ? std::ldexp(std::sqrt(v),exponent) : std::ldexp(v,2*exponent);
}

template<class T>
static void moments(const Series& a, Series& out, std::int64_t width, bool unbiased, bool root) {
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  auto* y=reinterpret_cast<T*>(out.raw_data());
  const auto rows=out.numel();
  auto compute=[&](auto first,auto last) {
    for (auto i=first;i<last;++i)
      y[i]=width ? T(moment(x+i*width,width,unbiased,root)) : std::numeric_limits<T>::quiet_NaN();
  };
  if (rows==1) compute(0,1);
  else pluss::msharp::parallel_for(0,rows,std::max<std::int64_t>(1,32768/std::max<std::int64_t>(1,width)),compute);
}

void moments_cpu(const Series& a, Series& out, std::int64_t width, bool unbiased, bool root) {
  if (a.scalar_type()==ScalarType::Float32) moments<float>(a,out,width,unbiased,root);
  else moments<double>(a,out,width,unbiased,root);
}

// Sum of floating-point data over one dimension: contiguous rows use the vector sum, a strided reduction adds whole
// rows into the output so memory is read in order, and the independent outputs are split over threads.
template <class T>
static void sum_dim_float_(const Series& a, std::int64_t dim, Series& out, bool mean=false) {
  std::vector<std::int64_t> out_sz;
  std::int64_t outer, reduce, inner;
  shape_for_reduce(a, dim, out_sz, outer, reduce, inner);
  const T* ap = reinterpret_cast<const T*>(a.raw_data());
  T* op = reinterpret_cast<T*>(out.raw_data());
  if (!out.numel()) return;
  if (!reduce) {
    std::fill_n(op,out.numel(),mean ? std::numeric_limits<T>::quiet_NaN() : T(0));
    return;
  }
  const std::int64_t work = outer * reduce * inner;
  const bool par = work >= (1LL << 17);
  if (inner == 1) {
    auto rows = [&](std::int64_t o0, std::int64_t o1) {
      for (std::int64_t o = o0; o < o1; ++o) {
        const T* x = ap + o * reduce;
        op[o] = static_cast<T>(sum_real_fast_(x,reduce,mean));
      }
    };
    if (par && outer > 1) pluss::msharp::parallel_for(0, outer, std::max<std::int64_t>(1, (1LL << 15) / std::max<std::int64_t>(reduce, 1)), rows);
    else rows(0, outer);
    return;
  }
  constexpr std::int64_t kBlock = 256;
  const std::int64_t blocks = (inner + kBlock - 1) / kBlock;
  auto cols = [&](std::int64_t t0, std::int64_t t1) {
    for (std::int64_t t = t0; t < t1; ++t) {
      const std::int64_t o = t / blocks, j0 = (t % blocks) * kBlock, j1 = std::min(inner, j0 + kBlock);
      T* dst = op + o * inner;
      std::array<double,kBlock> acc{};
      for (std::int64_t r = 0; r < reduce; ++r) {
        const T* src = ap + (o * reduce + r) * inner;
        for (std::int64_t j = j0; j < j1; ++j) acc[j-j0] += src[j];
      }
      for (std::int64_t j = j0; j < j1; ++j) {
        const double value = acc[j-j0];
        dst[j] = static_cast<T>(std::isfinite(value) && reduce>4
            ? (mean ? value/reduce : value)
            : precise_sum(ap+o*reduce*inner+j,reduce,mean,0,inner));
      }
    }
  };
  if (par && outer * blocks > 1) pluss::msharp::parallel_for(0, outer * blocks, 1, cols);
  else cols(0, outer * blocks);
}

void mean_dim_float(const Series& a, std::int64_t dim, Series& out) {
  if (a.scalar_type()==ScalarType::Float32) sum_dim_float_<float>(a,dim,out,true);
  else sum_dim_float_<double>(a,dim,out,true);
}

void sum_dim(const Series& a, std::int64_t dim, Series& out) {
  PLUSS_CHECK(a.is_contiguous(), "sum_dim: requires contiguous");
  switch (a.scalar_type()) {
    case ScalarType::Bool:
      PLUSS_CHECK(out.scalar_type() == ScalarType::Int64, "sum_dim: bool input expects Int64 output");
      reduce_dim_impl<std::int64_t,std::uint8_t,std::int64_t>(
        a, dim, out,
        [](std::uint8_t x){ return static_cast<std::int64_t>(x != 0); },
        [](std::int64_t acc, std::int64_t){ return acc; },
        [](){ return static_cast<std::int64_t>(0); },
        [](std::int64_t acc, std::int64_t x){ return acc + x; }
      );
      return;
    case ScalarType::Float64:
      if (out.scalar_type() == ScalarType::Float64) { sum_dim_float_<double>(a, dim, out); return; }
      reduce_dim_impl<double,double,double>(a,dim,out,[](double x){return x;},[](double acc, std::int64_t){return acc;},[](){return 0.0;},[](double acc,double x){return acc+x;});
      return;
    case ScalarType::Float32:
      if (out.scalar_type() == ScalarType::Float32) { sum_dim_float_<float>(a, dim, out); return; }
      reduce_dim_impl<float,float,float>(a,dim,out,[](float x){return x;},[](float acc, std::int64_t){return acc;},[](){return 0.0f;},[](float acc,float x){return acc+x;});
      return;
    case ScalarType::Float16:
      reduce_dim_impl<float,Float16,Float16>(a,dim,out,load_f16,[](float acc, std::int64_t){return store_f16(acc);},[](){return 0.0f;},[](float acc,float x){return acc+x;});
      return;
    case ScalarType::BFloat16:
      reduce_dim_impl<float,BFloat16,BFloat16>(a,dim,out,load_bf16,[](float acc, std::int64_t){return store_bf16(acc);},[](){return 0.0f;},[](float acc,float x){return acc+x;});
      return;
    case ScalarType::Int64:
      reduce_dim_impl<std::int64_t,std::int64_t,std::int64_t>(a,dim,out,[](std::int64_t x){return x;},[](std::int64_t acc, std::int64_t){return acc;},[](){return (std::int64_t)0;},[](std::int64_t acc,std::int64_t x){return acc+x;});
      return;

    case ScalarType::Int32:
      reduce_dim_impl<std::int64_t,std::int32_t,std::int32_t>(a,dim,out,[](std::int32_t x){return (std::int64_t)x;},
        [](std::int64_t acc, std::int64_t){return (std::int32_t)acc;},[](){return (std::int64_t)0;},[](std::int64_t acc,std::int64_t x){return acc+x;});
      return;
    case ScalarType::Int16:
      reduce_dim_impl<std::int64_t,std::int16_t,std::int16_t>(a,dim,out,[](std::int16_t x){return (std::int64_t)x;},
        [](std::int64_t acc, std::int64_t){return (std::int16_t)acc;},[](){return (std::int64_t)0;},[](std::int64_t acc,std::int64_t x){return acc+x;});
      return;
    case ScalarType::Int8:
      reduce_dim_impl<std::int64_t,std::int8_t,std::int8_t>(a,dim,out,[](std::int8_t x){return (std::int64_t)x;},
        [](std::int64_t acc, std::int64_t){return (std::int8_t)acc;},[](){return (std::int64_t)0;},[](std::int64_t acc,std::int64_t x){return acc+x;});
      return;
    case ScalarType::UInt64:
      reduce_dim_impl<std::uint64_t,std::uint64_t,std::uint64_t>(a,dim,out,[](std::uint64_t x){return x;},
        [](std::uint64_t acc, std::int64_t){return acc;},[](){return (std::uint64_t)0;},[](std::uint64_t acc,std::uint64_t x){return acc+x;});
      return;
    case ScalarType::UInt32:
      reduce_dim_impl<std::uint64_t,std::uint32_t,std::uint32_t>(a,dim,out,[](std::uint32_t x){return (std::uint64_t)x;},
        [](std::uint64_t acc, std::int64_t){return (std::uint32_t)acc;},[](){return (std::uint64_t)0;},[](std::uint64_t acc,std::uint64_t x){return acc+x;});
      return;
    case ScalarType::UInt16:
      reduce_dim_impl<std::uint64_t,std::uint16_t,std::uint16_t>(a,dim,out,[](std::uint16_t x){return (std::uint64_t)x;},
        [](std::uint64_t acc, std::int64_t){return (std::uint16_t)acc;},[](){return (std::uint64_t)0;},[](std::uint64_t acc,std::uint64_t x){return acc+x;});
      return;
    case ScalarType::UInt8:
      reduce_dim_impl<std::uint64_t,std::uint8_t,std::uint8_t>(a,dim,out,[](std::uint8_t x){return (std::uint64_t)x;},
        [](std::uint64_t acc, std::int64_t){return (std::uint8_t)acc;},[](){return (std::uint64_t)0;},[](std::uint64_t acc,std::uint64_t x){return acc+x;});
      return;
    case ScalarType::Complex64:
      reduce_dim_impl<Complex64,Complex64,Complex64>(a,dim,out,
        [](Complex64 x){return x;},
        [](Complex64 acc, std::int64_t){return acc;},
        [](){return Complex64(0.0f,0.0f);},
        [](Complex64 acc, Complex64 x){ return acc + x; });
      return;
    case ScalarType::Complex128:
      reduce_dim_impl<Complex128,Complex128,Complex128>(a,dim,out,
        [](Complex128 x){return x;},
        [](Complex128 acc, std::int64_t){return acc;},
        [](){return Complex128(0.0,0.0);},
        [](Complex128 acc, Complex128 x){ return acc + x; });
      return;
default: break;
  }
  throw_error("sum_dim: dtype not implemented");
}

void prod_dim(const Series& a, std::int64_t dim, Series& out) {
  PLUSS_CHECK(a.is_contiguous(), "prod_dim: requires contiguous");
  switch (a.scalar_type()) {
    case ScalarType::Float64:
      reduce_dim_impl<double,double,double>(a,dim,out,[](double x){return x;},[](double acc, std::int64_t){return acc;},[](){return 1.0;},[](double acc,double x){return acc*x;});
      return;
    case ScalarType::Float32:
      reduce_dim_impl<float,float,float>(a,dim,out,[](float x){return x;},[](float acc, std::int64_t){return acc;},[](){return 1.0f;},[](float acc,float x){return acc*x;});
      return;

    case ScalarType::Float16:
      reduce_dim_impl<float,Float16,Float16>(a,dim,out,load_f16,[](float acc, std::int64_t){return store_f16(acc);},[](){return 1.0f;},[](float acc,float x){return acc*x;});
      return;
    case ScalarType::BFloat16:
      reduce_dim_impl<float,BFloat16,BFloat16>(a,dim,out,load_bf16,[](float acc, std::int64_t){return store_bf16(acc);},[](){return 1.0f;},[](float acc,float x){return acc*x;});
      return;
    case ScalarType::Int64:
      reduce_dim_impl<std::uint64_t,std::int64_t,std::int64_t>(a,dim,out,
        [](auto x){ return static_cast<std::uint64_t>(x); },
        [](std::uint64_t acc, std::int64_t){ return static_cast<std::int64_t>(acc); },
        []{ return std::uint64_t{1}; }, [](auto acc,auto x){ return acc*x; });
      return;
    case ScalarType::UInt64:
      reduce_dim_impl<std::uint64_t,std::uint64_t,std::uint64_t>(a,dim,out,
        [](auto x){ return static_cast<std::uint64_t>(x); },
        [](std::uint64_t acc, std::int64_t){ return static_cast<std::uint64_t>(acc); },
        []{ return std::uint64_t{1}; }, [](auto acc,auto x){ return acc*x; });
      return;
    case ScalarType::Int32:
      reduce_dim_impl<std::uint64_t,std::int32_t,std::int32_t>(a,dim,out,
        [](auto x){ return static_cast<std::uint64_t>(x); },
        [](std::uint64_t acc, std::int64_t){ return static_cast<std::int32_t>(acc); },
        []{ return std::uint64_t{1}; }, [](auto acc,auto x){ return acc*x; });
      return;
    case ScalarType::Complex64:
      reduce_dim_impl<Complex64,Complex64,Complex64>(a,dim,out,
        [](Complex64 x){return x;},
        [](Complex64 acc, std::int64_t){return acc;},
        [](){return Complex64(1.0f,0.0f);},
        [](Complex64 acc, Complex64 x){ return acc * x; });
      return;
    case ScalarType::Complex128:
      reduce_dim_impl<Complex128,Complex128,Complex128>(a,dim,out,
        [](Complex128 x){return x;},
        [](Complex128 acc, std::int64_t){return acc;},
        [](){return Complex128(1.0,0.0);},
        [](Complex128 acc, Complex128 x){ return acc * x; });
      return;
default: break;
  }
  throw_error("prod_dim: dtype not implemented");
}

void amax_dim(const Series& a, std::int64_t dim, Series& out) {
  PLUSS_CHECK(a.is_contiguous(), "amax_dim: requires contiguous");
  switch (a.scalar_type()) {
    case ScalarType::Complex64: return complex_extrema_dim<Complex64,true>(a,dim,out);
    case ScalarType::Complex128: return complex_extrema_dim<Complex128,true>(a,dim,out);
    case ScalarType::Bool:
      if (extremum_last_axis_<std::uint8_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::uint8_t,std::uint8_t,std::uint8_t>(a,dim,out,[](std::uint8_t x){return x;},[](std::uint8_t acc, std::int64_t){return acc;},[](){return (std::uint8_t)0;},[](std::uint8_t acc,std::uint8_t x){return (std::uint8_t)std::max(acc,x);});
      return;
    case ScalarType::Float64:
      if (extremum_last_axis_<double, true>(a, dim, out)) return;
      reduce_dim_impl<double,double,double>(a,dim,out,[](double x){return x;},[](double acc, std::int64_t){return acc;},[](){return -std::numeric_limits<double>::infinity();},nan_propagating_max<double>);
      return;
    case ScalarType::Float32:
      if (extremum_last_axis_<float, true>(a, dim, out)) return;
      reduce_dim_impl<float,float,float>(a,dim,out,[](float x){return x;},[](float acc, std::int64_t){return acc;},[](){return -std::numeric_limits<float>::infinity();},nan_propagating_max<float>);
      return;
    case ScalarType::Int64:
      if (extremum_last_axis_<std::int64_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::int64_t,std::int64_t,std::int64_t>(a,dim,out,[](std::int64_t x){return x;},[](std::int64_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int64_t>::min();},[](std::int64_t acc,std::int64_t x){return std::max(acc,x);});
      return;
    case ScalarType::UInt64:
      if (extremum_last_axis_<std::uint64_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::uint64_t,std::uint64_t,std::uint64_t>(a,dim,out,[](std::uint64_t x){return x;},[](std::uint64_t acc, std::int64_t){return acc;},[](){return (std::uint64_t)0;},[](std::uint64_t acc,std::uint64_t x){return std::max(acc,x);});
      return;

    case ScalarType::Float16:
      if (extremum_last_axis_<Float16, true>(a, dim, out)) return;
      reduce_dim_impl<float,Float16,Float16>(a,dim,out,load_f16,[](float acc, std::int64_t){return store_f16(acc);},[](){return -std::numeric_limits<float>::infinity();},nan_propagating_max<float>);
      return;
    case ScalarType::BFloat16:
      if (extremum_last_axis_<BFloat16, true>(a, dim, out)) return;
      reduce_dim_impl<float,BFloat16,BFloat16>(a,dim,out,load_bf16,[](float acc, std::int64_t){return store_bf16(acc);},[](){return -std::numeric_limits<float>::infinity();},nan_propagating_max<float>);
      return;
    case ScalarType::Float8E4M3FN:
      if (extremum_last_axis_<Float8E4M3FN, true>(a, dim, out)) return;
      reduce_dim_impl<float,Float8E4M3FN,Float8E4M3FN>(
          a, dim, out, load_f8e4m3fn,
          [](float acc, std::int64_t){ return store_f8e4m3fn(acc); },
          [](){ return -std::numeric_limits<float>::infinity(); },
          nan_propagating_max<float>);
      return;
    case ScalarType::Float8E5M2:
      if (extremum_last_axis_<Float8E5M2, true>(a, dim, out)) return;
      reduce_dim_impl<float,Float8E5M2,Float8E5M2>(
          a, dim, out, load_f8e5m2,
          [](float acc, std::int64_t){ return store_f8e5m2(acc); },
          [](){ return -std::numeric_limits<float>::infinity(); },
          nan_propagating_max<float>);
      return;
    case ScalarType::Int32:
      if (extremum_last_axis_<std::int32_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::int32_t,std::int32_t,std::int32_t>(a,dim,out,[](std::int32_t x){return x;},[](std::int32_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int32_t>::min();},[](std::int32_t acc,std::int32_t x){return std::max(acc,x);});
      return;
    case ScalarType::Int16:
      if (extremum_last_axis_<std::int16_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::int16_t,std::int16_t,std::int16_t>(a,dim,out,[](std::int16_t x){return x;},[](std::int16_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int16_t>::min();},[](std::int16_t acc,std::int16_t x){return (std::int16_t)std::max(acc,x);});
      return;
    case ScalarType::Int8:
      if (extremum_last_axis_<std::int8_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::int8_t,std::int8_t,std::int8_t>(a,dim,out,[](std::int8_t x){return x;},[](std::int8_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int8_t>::min();},[](std::int8_t acc,std::int8_t x){return (std::int8_t)std::max(acc,x);});
      return;
    case ScalarType::UInt32:
      if (extremum_last_axis_<std::uint32_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::uint32_t,std::uint32_t,std::uint32_t>(a,dim,out,[](std::uint32_t x){return x;},[](std::uint32_t acc, std::int64_t){return acc;},[](){return (std::uint32_t)0;},[](std::uint32_t acc,std::uint32_t x){return (std::uint32_t)std::max(acc,x);});
      return;
    case ScalarType::UInt16:
      if (extremum_last_axis_<std::uint16_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::uint16_t,std::uint16_t,std::uint16_t>(a,dim,out,[](std::uint16_t x){return x;},[](std::uint16_t acc, std::int64_t){return acc;},[](){return (std::uint16_t)0;},[](std::uint16_t acc,std::uint16_t x){return (std::uint16_t)std::max(acc,x);});
      return;
    case ScalarType::UInt8:
      if (extremum_last_axis_<std::uint8_t, true>(a, dim, out)) return;
      reduce_dim_impl<std::uint8_t,std::uint8_t,std::uint8_t>(a,dim,out,[](std::uint8_t x){return x;},[](std::uint8_t acc, std::int64_t){return acc;},[](){return (std::uint8_t)0;},[](std::uint8_t acc,std::uint8_t x){return (std::uint8_t)std::max(acc,x);});
      return;
default: break;
  }
  throw_error("amax_dim: dtype not implemented");
}

void amin_dim(const Series& a, std::int64_t dim, Series& out) {
  PLUSS_CHECK(a.is_contiguous(), "amin_dim: requires contiguous");
  switch (a.scalar_type()) {
    case ScalarType::Complex64: return complex_extrema_dim<Complex64,false>(a,dim,out);
    case ScalarType::Complex128: return complex_extrema_dim<Complex128,false>(a,dim,out);
    case ScalarType::Bool:
      if (extremum_last_axis_<std::uint8_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::uint8_t,std::uint8_t,std::uint8_t>(a,dim,out,[](std::uint8_t x){return x;},[](std::uint8_t acc, std::int64_t){return acc;},[](){return (std::uint8_t)1;},[](std::uint8_t acc,std::uint8_t x){return (std::uint8_t)std::min(acc,x);});
      return;
    case ScalarType::Float64:
      if (extremum_last_axis_<double, false>(a, dim, out)) return;
      reduce_dim_impl<double,double,double>(a,dim,out,[](double x){return x;},[](double acc, std::int64_t){return acc;},[](){return std::numeric_limits<double>::infinity();},nan_propagating_min<double>);
      return;
    case ScalarType::Float32:
      if (extremum_last_axis_<float, false>(a, dim, out)) return;
      reduce_dim_impl<float,float,float>(a,dim,out,[](float x){return x;},[](float acc, std::int64_t){return acc;},[](){return std::numeric_limits<float>::infinity();},nan_propagating_min<float>);
      return;
    case ScalarType::Int64:
      if (extremum_last_axis_<std::int64_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::int64_t,std::int64_t,std::int64_t>(a,dim,out,[](std::int64_t x){return x;},[](std::int64_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int64_t>::max();},[](std::int64_t acc,std::int64_t x){return std::min(acc,x);});
      return;
    case ScalarType::UInt64:
      if (extremum_last_axis_<std::uint64_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::uint64_t,std::uint64_t,std::uint64_t>(a,dim,out,[](std::uint64_t x){return x;},[](std::uint64_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::uint64_t>::max();},[](std::uint64_t acc,std::uint64_t x){return std::min(acc,x);});
      return;

    case ScalarType::Float16:
      if (extremum_last_axis_<Float16, false>(a, dim, out)) return;
      reduce_dim_impl<float,Float16,Float16>(a,dim,out,load_f16,[](float acc, std::int64_t){return store_f16(acc);},[](){return std::numeric_limits<float>::infinity();},nan_propagating_min<float>);
      return;
    case ScalarType::BFloat16:
      if (extremum_last_axis_<BFloat16, false>(a, dim, out)) return;
      reduce_dim_impl<float,BFloat16,BFloat16>(a,dim,out,load_bf16,[](float acc, std::int64_t){return store_bf16(acc);},[](){return std::numeric_limits<float>::infinity();},nan_propagating_min<float>);
      return;
    case ScalarType::Float8E4M3FN:
      if (extremum_last_axis_<Float8E4M3FN, false>(a, dim, out)) return;
      reduce_dim_impl<float,Float8E4M3FN,Float8E4M3FN>(
          a, dim, out, load_f8e4m3fn,
          [](float acc, std::int64_t){ return store_f8e4m3fn(acc); },
          [](){ return std::numeric_limits<float>::infinity(); },
          nan_propagating_min<float>);
      return;
    case ScalarType::Float8E5M2:
      if (extremum_last_axis_<Float8E5M2, false>(a, dim, out)) return;
      reduce_dim_impl<float,Float8E5M2,Float8E5M2>(
          a, dim, out, load_f8e5m2,
          [](float acc, std::int64_t){ return store_f8e5m2(acc); },
          [](){ return std::numeric_limits<float>::infinity(); },
          nan_propagating_min<float>);
      return;
    case ScalarType::Int32:
      if (extremum_last_axis_<std::int32_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::int32_t,std::int32_t,std::int32_t>(a,dim,out,[](std::int32_t x){return x;},[](std::int32_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int32_t>::max();},[](std::int32_t acc,std::int32_t x){return std::min(acc,x);});
      return;
    case ScalarType::Int16:
      if (extremum_last_axis_<std::int16_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::int16_t,std::int16_t,std::int16_t>(a,dim,out,[](std::int16_t x){return x;},[](std::int16_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int16_t>::max();},[](std::int16_t acc,std::int16_t x){return (std::int16_t)std::min(acc,x);});
      return;
    case ScalarType::Int8:
      if (extremum_last_axis_<std::int8_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::int8_t,std::int8_t,std::int8_t>(a,dim,out,[](std::int8_t x){return x;},[](std::int8_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::int8_t>::max();},[](std::int8_t acc,std::int8_t x){return (std::int8_t)std::min(acc,x);});
      return;
    case ScalarType::UInt32:
      if (extremum_last_axis_<std::uint32_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::uint32_t,std::uint32_t,std::uint32_t>(a,dim,out,[](std::uint32_t x){return x;},[](std::uint32_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::uint32_t>::max();},[](std::uint32_t acc,std::uint32_t x){return (std::uint32_t)std::min(acc,x);});
      return;
    case ScalarType::UInt16:
      if (extremum_last_axis_<std::uint16_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::uint16_t,std::uint16_t,std::uint16_t>(a,dim,out,[](std::uint16_t x){return x;},[](std::uint16_t acc, std::int64_t){return acc;},[](){return std::numeric_limits<std::uint16_t>::max();},[](std::uint16_t acc,std::uint16_t x){return (std::uint16_t)std::min(acc,x);});
      return;
    case ScalarType::UInt8:
      if (extremum_last_axis_<std::uint8_t, false>(a, dim, out)) return;
      reduce_dim_impl<std::uint8_t,std::uint8_t,std::uint8_t>(a,dim,out,[](std::uint8_t x){return x;},[](std::uint8_t acc, std::int64_t){return acc;},[](){return (std::uint8_t)255;},[](std::uint8_t acc,std::uint8_t x){return (std::uint8_t)std::min(acc,x);});
      return;
default: break;
  }
  throw_error("amin_dim: dtype not implemented");
}

// Test stored values directly. Floating negative zero is false, NaN is
// true and either component can make a complex value true.
template<bool All>
static void logical_dim(const Series& a, std::int64_t dim, Series& out) {
  PLUSS_CHECK(a.is_contiguous() && out.scalar_type()==ScalarType::Bool, "invalid logical reduction");
  auto* y=reinterpret_cast<std::uint8_t*>(out.raw_data());
  std::vector<std::int64_t> shape;
  std::int64_t outer,width,inner;
  shape_for_reduce(a,dim,shape,outer,width,inner);
  auto run=[&]<class T>(T) {
    const auto* x=reinterpret_cast<const T*>(a.raw_data());
    auto truth=[](T v) {
      if constexpr (std::is_same_v<T,Float16> || std::is_same_v<T,BFloat16>)
        return (v.x & 0x7fff)!=0;
      else if constexpr (std::is_same_v<T,Float8E4M3FN> || std::is_same_v<T,Float8E5M2>)
        return (v.x & 0x7f)!=0;
      else return v!=T{};
    };
    axis_blocks(outer,width,inner,[&](auto base,auto dst,auto n) {
      if (n==1) {
        bool result=All;
        for (std::int64_t k=0;k<width;++k) {
          if (truth(x[base+k*inner])!=All) { result=!All; break; }
        }
        y[dst]=result;
        return;
      }
      std::uint8_t lanes[axis_lanes];
      std::fill_n(lanes,n,All);
      for (std::int64_t k=0;k<width;++k) {
        for (std::int64_t j=0;j<n;++j) {
          const bool v=truth(x[base+k*inner+j]);
          if constexpr (All) lanes[j]&=v;
          else lanes[j]|=v;
        }
      }
      std::copy_n(lanes,n,y+dst);
    });
  };
  switch (a.scalar_type()) {
    case ScalarType::Bool:
    case ScalarType::UInt8: return run(std::uint8_t{});
    case ScalarType::UInt16: return run(std::uint16_t{});
    case ScalarType::UInt32: return run(std::uint32_t{});
    case ScalarType::UInt64: return run(std::uint64_t{});
    case ScalarType::Int8: return run(std::int8_t{});
    case ScalarType::Int16: return run(std::int16_t{});
    case ScalarType::Int32: return run(std::int32_t{});
    case ScalarType::Int64: return run(std::int64_t{});
    case ScalarType::Float8E4M3FN: return run(Float8E4M3FN{});
    case ScalarType::Float8E5M2: return run(Float8E5M2{});
    case ScalarType::BFloat16: return run(BFloat16{});
    case ScalarType::Float16: return run(Float16{});
    case ScalarType::Complex64: return run(Complex64{});
    case ScalarType::Complex128: return run(Complex128{});
    case ScalarType::Float32: return run(float{});
    case ScalarType::Float64: return run(double{});
    default: throw_error("unsupported logical reduction dtype");
  }
}

void all_dim(const Series& a,std::int64_t dim,Series& out) {
  logical_dim<true>(a,dim,out);
}

void any_dim(const Series& a,std::int64_t dim,Series& out) {
  logical_dim<false>(a,dim,out);
}

// Widen while loading, without a full-size Int64 or Float32 copy.
// Unsigned addition defines wrapping even for the signed Int64 boundary.
template<class T, bool count=false>
static void integer_sum(const Series& a, Series& out) {
  const auto* p=reinterpret_cast<const T*>(a.raw_data());
  auto total=block_sum<std::uint64_t>(a.numel(),[&](auto j) {
    if constexpr (count) return std::uint64_t(p[j]!=0);
    else return std::uint64_t(p[j]);
  });
  if (out.scalar_type()==ScalarType::UInt64)
    *reinterpret_cast<std::uint64_t*>(out.raw_data())=total;
  else if (out.scalar_type()==ScalarType::Int64)
    *reinterpret_cast<std::int64_t*>(out.raw_data())=std::bit_cast<std::int64_t>(total);
  else if (out.scalar_type()==ScalarType::Int32)
    *reinterpret_cast<std::int32_t*>(out.raw_data())=static_cast<std::int32_t>(total);
  else throw_error("sum: unexpected integer result type");
}

template<class T>
static void complex_sum(const Series& a, Series& out) {
  const auto* p=reinterpret_cast<const T*>(a.raw_data());
  auto result=block_sum<Complex128>(a.numel(),[&](auto j){return Complex128(p[j]);});
  *reinterpret_cast<T*>(out.raw_data())=T(result);
}

void sum_all(const Series& a, Series& out) {
  PLUSS_CHECK(a.is_contiguous(), "sum_all: requires contiguous");
  PLUSS_CHECK(out.numel()==1, "sum_all: out must be scalar");
  switch (a.scalar_type()) {
    case ScalarType::Bool: return integer_sum<std::uint8_t,true>(a,out);
    case ScalarType::UInt8: return integer_sum<std::uint8_t>(a,out);
    case ScalarType::UInt16: return integer_sum<std::uint16_t>(a,out);
    case ScalarType::UInt32: return integer_sum<std::uint32_t>(a,out);
    case ScalarType::UInt64: return integer_sum<std::uint64_t>(a,out);
    case ScalarType::Int8: return integer_sum<std::int8_t>(a,out);
    case ScalarType::Int16: return integer_sum<std::int16_t>(a,out);
    case ScalarType::Int32: return integer_sum<std::int32_t>(a,out);
    case ScalarType::Int64: return integer_sum<std::int64_t>(a,out);
    case ScalarType::Float64: {
      const auto* ap = reinterpret_cast<const double*>(a.raw_data());
      const double acc = sum_real_fast_(ap, a.numel());
      *reinterpret_cast<double*>(out.raw_data()) = acc;
      return;
    }
    case ScalarType::Float32: {
      const auto* ap = reinterpret_cast<const float*>(a.raw_data());
      const float acc = static_cast<float>(sum_real_fast_(ap, a.numel()));
      *reinterpret_cast<float*>(out.raw_data()) = acc;
      return;
    }

    case ScalarType::Float16:
    case ScalarType::BFloat16: {
      const bool half=a.scalar_type()==ScalarType::Float16;
      const auto* p=a.raw_data();
      const float total=float(half ? narrow_total(reinterpret_cast<const Float16*>(p),a.numel())
                                   : narrow_total(reinterpret_cast<const BFloat16*>(p),a.numel()));
      if (half) *reinterpret_cast<Float16*>(out.raw_data())=float16_from_float(total);
      else *reinterpret_cast<BFloat16*>(out.raw_data())=bfloat16_from_float(total);
      return;
    }
    case ScalarType::Float8E4M3FN:
    case ScalarType::Float8E5M2: {
      PLUSS_CHECK(out.scalar_type()==ScalarType::Float32,"FP8 sum requires FP32 output");
      const bool e4=a.scalar_type()==ScalarType::Float8E4M3FN;
      const auto* p=reinterpret_cast<const std::uint8_t*>(a.raw_data());
      static const auto table=[] {
        std::array<std::array<float,256>,2> decode{};
        for (int j=0;j<256;++j) {
          auto x=static_cast<std::uint8_t>(j);
          decode[0][j]=float8e4m3fn_to_float({x});
          decode[1][j]=float8e5m2_to_float({x});
        }
        return decode;
      }();
      const auto& values=table[e4 ? 0 : 1];
      *reinterpret_cast<float*>(out.raw_data())=float(block_sum(a.numel(),[&](auto j){return double(values[p[j]]);}));
      return;
    }
    case ScalarType::Complex64: return complex_sum<Complex64>(a,out);
    case ScalarType::Complex128: return complex_sum<Complex128>(a,out);
    default: break;
  }
  throw_error("sum_all: dtype not implemented");
}

// Never round a partial sum to the destination dtype before division.
// Complex components can be accessed as interleaved real values (std::complex).
template<class T>
static void mean_components(const Series& a, Series& out, std::int64_t count, std::int64_t stride) {
  constexpr bool complex=std::is_same_v<T,Complex64> || std::is_same_v<T,Complex128>;
  const auto* src=reinterpret_cast<const T*>(a.raw_data());
  auto* dst=reinterpret_cast<T*>(out.raw_data());
  const auto grain=std::max<std::int64_t>(1,32768/std::max<std::int64_t>(count,1));
  auto body=[&](auto first,auto end) {
    for (auto i=first;i<end;++i) {
      const auto start=(i/stride)*count*stride+i%stride;
      if constexpr (complex) {
        using R=typename T::value_type;
        auto component=[&](int part) {
          if (!count) return std::numeric_limits<R>::quiet_NaN();
          const R* values=reinterpret_cast<const R*>(src+start)+part;
          const auto step=2*stride;
          if (count<=64) return R(precise_sum(values,count,true,0,step));
          const double total=block_sum(count,[&](auto j){return double(values[j*step]);});
          return R(std::isfinite(total) ? total/count : precise_sum(values,count,true,0,step));
        };
        dst[i]=T(component(0),component(1));
      } else {
        const double total=count ? narrow_total(src+start,count,stride) : 0.;
        const float result=count ? float(total/count) : std::numeric_limits<float>::quiet_NaN();
        if constexpr (std::is_same_v<T,Float16>) dst[i]=float16_from_float(result);
        else dst[i]=bfloat16_from_float(result);
      }
    }
  };
  if (out.numel()==1) body(std::int64_t(0),std::int64_t(1));
  else pluss::msharp::parallel_for(0,out.numel(),grain,body);
}

void mean_other(const Series& a, Series& out, std::int64_t count, std::int64_t stride) {
  PLUSS_CHECK(a.is_contiguous() && a.scalar_type()==out.scalar_type(),"mean: incompatible tensors");
  if (!out.numel()) return;
  switch (a.scalar_type()) {
    case ScalarType::Float16: return mean_components<Float16>(a,out,count,stride);
    case ScalarType::BFloat16: return mean_components<BFloat16>(a,out,count,stride);
    case ScalarType::Complex64: return mean_components<Complex64>(a,out,count,stride);
    case ScalarType::Complex128: return mean_components<Complex128>(a,out,count,stride);
    default: throw_error("mean: dtype not implemented");
  }
}

void mean_all(const Series& a, Series& out) {
  if (a.scalar_type()==ScalarType::Float32 || a.scalar_type()==ScalarType::Float64) {
    PLUSS_CHECK(a.is_contiguous() && out.numel()==1 && a.scalar_type()==out.scalar_type(), "mean_all: incompatible tensors");
    if (a.scalar_type()==ScalarType::Float32)
      *reinterpret_cast<float*>(out.raw_data())=float(sum_real_fast_(reinterpret_cast<const float*>(a.raw_data()),a.numel(),true));
    else *reinterpret_cast<double*>(out.raw_data())=sum_real_fast_(reinterpret_cast<const double*>(a.raw_data()),a.numel(),true);
    return;
  }
  mean_other(a,out,a.numel(),1);
}

} // namespace
