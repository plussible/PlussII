#include "CodeM/core/Complex.h"
#include "NarrowMath.h"
#include "VectorMath.h"
#include "MSharp/Parallel.h"
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && PLUSS_HAS_ACCELERATE
#include <Accelerate/Accelerate.h>
#endif
#include "CodeM/native/cpu/ActivationKernels.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/ScalarType.h"
#include "CodeM/core/SeriesIterator.h"
#include "CodeM/core/Half.h"

#include <cmath>
#include <algorithm>
#include <cstring>

namespace pluss::codem::native::cpu {

template <class InT, class OutT, class ToF, class FromF, class Fn>
static void unary_apply_convert(const Series& a, Series& out, ToF&& to_f, FromF&& from_f, Fn&& fn) {
  SeriesIterator it = SeriesIterator::unary(a, out);
  auto* op = reinterpret_cast<OutT*>(out.raw_data());
  const auto* ap = reinterpret_cast<const InT*>(a.raw_data());
  it.for_each_index([&](std::int64_t, std::int64_t ao, std::int64_t, std::int64_t oo){
    const float xf = to_f(ap[ao]);
    op[oo] = from_f(fn(xf));
  });
}

template <class T, class Fn>
static void unary_apply(const Series& a, Series& out, Fn&& fn) {
  SeriesIterator it = SeriesIterator::unary(a, out);
  auto* op = reinterpret_cast<T*>(out.raw_data());
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  it.for_each_index([&](std::int64_t, std::int64_t ao, std::int64_t, std::int64_t oo){
    op[oo] = fn(ap[ao]);
  });
}

static void check_real(const Series& a, const char* name) {
  if (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128) {
    throw_error(std::string(name) + ": complex dtype not supported");
  }
}

static inline float sigmoidf(float x) {
  // stable sigmoid
  if (x >= 0) {
    const float z = std::exp(-x);
    return 1.0f / (1.0f + z);
  } else {
    const float z = std::exp(x);
    return z / (1.0f + z);
  }
}



template<class T>
static void exp_tile(T* values, int n) {
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && PLUSS_HAS_ACCELERATE
  if constexpr (sizeof(T)==4) vvexpf(values,values,&n);
  else vvexp(values,values,&n);
#else
  math_span::apply<math_span::Op::exp>(values,values,n);
#endif
}

// exp(-|x|) stays in range even when the conventional exp(-x) overflows.
// Work in cache-sized tiles and reuse the output for the exponential.
template<class T>
static void sigmoid_dense(const Series& a, Series& out) {
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  auto* y=reinterpret_cast<T*>(out.raw_data());
  pluss::msharp::parallel_for(0,a.numel(),16384,[&](std::int64_t first,std::int64_t last) {
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && PLUSS_HAS_ACCELERATE
    for (auto base=first;base<last;base+=2048) {
      const int n=int(std::min<std::int64_t>(2048,last-base));
      for (int j=0;j<n;++j) y[base+j]=-std::abs(x[base+j]);
      exp_tile(y+base,n);
      for (int j=0;j<n;++j) {
        const T z=y[base+j];
        y[base+j]=(x[base+j]<0 ? z : T(1))/(T(1)+z);
      }
    }
#else
    // Keep sign selection, exp(-abs(x)) and the quotient in registers.
    math_span::apply<math_span::Op::sigmoid>(x+first,y+first,last-first);
#endif
  });
}

static bool fast_sigmoid_contig(const Series& a, Series& out) {
  if (!a.is_contiguous() || !out.is_contiguous() || a.raw_data()==out.raw_data() ||
      a.scalar_type()!=out.scalar_type() || a.numel()!=out.numel()) return false;
  if (a.scalar_type()==ScalarType::Float32) sigmoid_dense<float>(a,out);
  else if (a.scalar_type()==ScalarType::Float64) sigmoid_dense<double>(a,out);
  else return false;
  return true;
}

// Choose the exponential with nonpositive real part. This bounds the
// magnitude by one even for large negative logits. Avoid complex division
// outside the ill-conditioned neighborhoods of the poles.
template<class C>
static void sigmoid_complex(const Series& a,Series& out) {
  using T=typename C::value_type;
  auto scalar=[](C z) {
    if (z.real()>=0) return C(1)/(C(1)+std::exp(-z));
    C w=std::exp(z);
    return w/(C(1)+w);
  };
  if (!a.is_contiguous() || !out.is_contiguous() || a.numel()<16 ||
      dispatch::arithmetic().selected.route==dispatch::Route::Baseline ||
      std::fegetround()!=FE_TONEAREST) {
    unary_apply<C>(a,out,scalar);
    return;
  }
  const auto* x=reinterpret_cast<const C*>(a.raw_data());
  auto* y=reinterpret_cast<C*>(out.raw_data());
  pluss::msharp::parallel_for(0,a.numel(),8192,[&](std::int64_t first,std::int64_t last) {
    constexpr int tile=256;
    alignas(64) T mag[tile],angle[tile],sn[tile],cs[tile];
    for (auto base=first;base<last;base+=tile) {
      int n=int(std::min<std::int64_t>(tile,last-base));
      for (int j=0;j<n;++j) {
        mag[j]=-std::abs(x[base+j].real());
        angle[j]=x[base+j].imag();
      }
      math_span::apply<math_span::Op::exp>(mag,mag,n);
      math_span::apply<math_span::Op::sin>(angle,sn,n);
      math_span::apply<math_span::Op::cos>(angle,cs,n);
      for (int j=0;j<n;++j) {
        C z=x[base+j];
        T u=mag[j]*cs[j], v=mag[j]*sn[j], r=1+u;
        T den=r*r+v*v;
        if (!(den>=T(.25)) || !std::isfinite(z.real()) || !std::isfinite(z.imag())) {
          y[base+j]=scalar(z);
          continue;
        }
        y[base+j]=C((z.real()>=0 ? r : u*r+v*v)/den,v/den);
      }
    }
  });
}

void sigmoid(const Series& a, Series& out) {
  if (fast_sigmoid_contig(a,out)) return;
  if (a.scalar_type()==ScalarType::Complex64) return sigmoid_complex<Complex64>(a,out);
  if (a.scalar_type()==ScalarType::Complex128) return sigmoid_complex<Complex128>(a,out);
  auto tile=[](const float* x,float* y,int n) {
    math_span::apply<math_span::Op::sigmoid>(x,y,n);
  };
  if (a.scalar_type()==ScalarType::Float16 && narrow::transform<Float16>(a,out,tile)) return;
  if (a.scalar_type()==ScalarType::BFloat16 && narrow::transform<BFloat16>(a,out,tile)) return;
  check_real(a, "sigmoid");
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_apply<double>(a, out, [](double x){ const double z=std::exp(-std::abs(x)); return (x<0 ? z : 1.)/(1.+z); }); return;
    case ScalarType::Float32: unary_apply<float>(a, out, [](float x){ return sigmoidf(x); }); return;
    case ScalarType::Float16:
      unary_apply_convert<Float16, Float16>(a, out,
        [](Float16 x){ return float16_to_float(x); },
        [](float y){ return float16_from_float(y); },
        [](float x){ return sigmoidf(x); });
      return;
    case ScalarType::BFloat16:
      unary_apply_convert<BFloat16, BFloat16>(a, out,
        [](BFloat16 x){ return bfloat16_to_float(x); },
        [](float y){ return bfloat16_from_float(y); },
        [](float x){ return sigmoidf(x); });
      return;
    default: break;
  }
  throw_error("sigmoid: dtype not implemented");
}

void sigmoid_inplace(const Series& a) {
  PLUSS_CHECK(a.is_contiguous(), "sigmoid_inplace: requires contiguous");
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type());
  sigmoid(a, out);
  std::memcpy(const_cast<std::byte*>(a.raw_data()), out.raw_data(), (std::size_t)(a.dtype().itemsize * a.numel()));
}

static inline float softplusf(float x, float beta, float threshold) {
  // Torch: softplus(x) = 1/beta * log(1 + exp(beta*x)), with threshold to avoid overflow
  const float bx = beta * x;
  if (bx > threshold) return x; // approx to x/beta? Torch returns x for large bx (since log(1+exp)=bx)
  return (1.0f / beta) * std::log1p(std::exp(bx));
}

void softplus(const Series& a, Series& out, double beta, double threshold) {
  check_real(a, "softplus");
  const float b = (float)beta;
  const float th = (float)threshold;
  switch (a.scalar_type()) {
    case ScalarType::Float64:
      unary_apply<double>(a, out, [&](double x){
        const double bx = beta * x;
        if (bx > threshold) return x;
        return (1.0/beta) * std::log1p(std::exp(bx));
      });
      return;
    case ScalarType::Float32:
      unary_apply<float>(a, out, [&](float x){ return softplusf(x,b,th); });
      return;
    case ScalarType::Float16:
      unary_apply_convert<Float16, Float16>(a, out,
        [](Float16 x){ return float16_to_float(x); },
        [](float y){ return float16_from_float(y); },
        [&](float x){ return softplusf(x,b,th); });
      return;
    case ScalarType::BFloat16:
      unary_apply_convert<BFloat16, BFloat16>(a, out,
        [](BFloat16 x){ return bfloat16_to_float(x); },
        [](float y){ return bfloat16_from_float(y); },
        [&](float x){ return softplusf(x,b,th); });
      return;
    default: break;
  }
  throw_error("softplus: dtype not implemented");
}

void softplus_inplace(const Series& a, double beta, double threshold) {
  PLUSS_CHECK(a.is_contiguous(), "softplus_inplace: requires contiguous");
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type());
  softplus(a, out, beta, threshold);
  std::memcpy(const_cast<std::byte*>(a.raw_data()), out.raw_data(), (std::size_t)(a.dtype().itemsize * a.numel()));
}

void silu(const Series& a, Series& out) {
  // silu(x) = x * sigmoid(x)
  check_real(a, "silu");
  switch (a.scalar_type()) {
    case ScalarType::Float64:
      unary_apply<double>(a, out, [](double x){ return x / (1.0 + std::exp(-x)); });
      return;
    case ScalarType::Float32:
      unary_apply<float>(a, out, [](float x){ return x * sigmoidf(x); });
      return;
    case ScalarType::Float16:
      unary_apply_convert<Float16, Float16>(a, out,
        [](Float16 x){ return float16_to_float(x); },
        [](float y){ return float16_from_float(y); },
        [](float x){ return x * sigmoidf(x); });
      return;
    case ScalarType::BFloat16:
      unary_apply_convert<BFloat16, BFloat16>(a, out,
        [](BFloat16 x){ return bfloat16_to_float(x); },
        [](float y){ return bfloat16_from_float(y); },
        [](float x){ return x * sigmoidf(x); });
      return;
    default: break;
  }
  throw_error("silu: dtype not implemented");
}

void silu_inplace(const Series& a) {
  PLUSS_CHECK(a.is_contiguous(), "silu_inplace: requires contiguous");
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type());
  silu(a,out);
  std::memcpy(const_cast<std::byte*>(a.raw_data()), out.raw_data(), (std::size_t)(a.dtype().itemsize * a.numel()));
}

// The tanh approximation is x * sigmoid(2*u). Use the negative
// magnitude exponential to keep the negative tail and its gradient.
template<class T>
static void gelu_pass(const T* x,const T* g,T* y,std::int64_t n,bool approximate) {
  constexpr T a=T(0.7978845608028654), b=T(0.044715);
  pluss::msharp::parallel_for(0,n,16384,[&](auto first,auto end) {
    if (!approximate) {
      for (auto i=first;i<end;++i) {
        const T v=x[i];
        const T cdf=T(.5)*std::erfc(-v*T(0.7071067811865475244));
        y[i]=g ? g[i]*(cdf+v*T(0.3989422804014327)*std::exp(T(-.5)*v*v)) : v*cdf;
      }
      return;
    }
    for (auto base=first;base<end;base+=2048) {
      const int count=int(std::min<std::int64_t>(2048,end-base));
      for (int j=0;j<count;++j) {
        const T v=std::abs(x[base+j]);
        y[base+j]=(-2*a)*(v+b*v*v*v);
      }
      exp_tile(y+base,count);
      for (int j=0;j<count;++j) {
        const auto i=base+j;
        const T v=x[i], z=y[i], inv=T(1)/(1+z);
        const T cdf=v<0 ? z*inv : inv;
        if (g) {
          const T slope=z==0 ? T(0) : 2*a*v*z*inv*inv*(1+3*b*v*v);
          y[i]=g[i]*(cdf+slope);
        } else y[i]=v*cdf;
      }
    }
  });
}

void gelu_forward_or_backward(const Series& input,const Series& grad,Series& out,bool approximate) {
  auto run=[&]<class T>() {
    gelu_pass(reinterpret_cast<const T*>(input.raw_data()),
              grad.defined() ? reinterpret_cast<const T*>(grad.raw_data()) : nullptr,
              reinterpret_cast<T*>(out.raw_data()),input.numel(),approximate);
  };
  if (input.scalar_type()==ScalarType::Float32) run.template operator()<float>();
  else run.template operator()<double>();
}

static inline float gelu_tanh_approx(float x) {
  // 0.5*x*(1+tanh(sqrt(2/pi)*(x+0.044715*x^3)))
  const float k0 = 0.7978845608028654f; // sqrt(2/pi)
  const float k1 = 0.044715f;
  const float x3 = x*x*x;
  return 0.5f*x*(1.0f + std::tanh(k0*(x + k1*x3)));
}

void gelu(const Series& a, Series& out, bool approximate) {
  check_real(a, "gelu");
  switch (a.scalar_type()) {
    case ScalarType::Float64:
      unary_apply<double>(a, out, [&](double x){
        if (approximate) {
          const double k0 = 0.7978845608028654;
          const double k1 = 0.044715;
          const double x3 = x*x*x;
          return 0.5*x*(1.0 + std::tanh(k0*(x + k1*x3)));
        }
        // exact using erf
        return 0.5*x*(1.0 + std::erf(x / std::sqrt(2.0)));
      });
      return;
    case ScalarType::Float32:
      unary_apply<float>(a, out, [&](float x){
        return approximate ? gelu_tanh_approx(x) : (0.5f*x*(1.0f + std::erff(x * 0.7071067811865475f)));
      });
      return;
    case ScalarType::Float16:
      unary_apply_convert<Float16, Float16>(a, out,
        [](Float16 x){ return float16_to_float(x); },
        [](float y){ return float16_from_float(y); },
        [&](float x){
          return approximate ? gelu_tanh_approx(x) : (0.5f*x*(1.0f + std::erff(x * 0.7071067811865475f)));
        });
      return;
    case ScalarType::BFloat16:
      unary_apply_convert<BFloat16, BFloat16>(a, out,
        [](BFloat16 x){ return bfloat16_to_float(x); },
        [](float y){ return bfloat16_from_float(y); },
        [&](float x){
          return approximate ? gelu_tanh_approx(x) : (0.5f*x*(1.0f + std::erff(x * 0.7071067811865475f)));
        });
      return;
    default: break;
  }
  throw_error("gelu: dtype not implemented");
}

void gelu_inplace(const Series& a, bool approximate) {
  PLUSS_CHECK(a.is_contiguous(), "gelu_inplace: requires contiguous");
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type());
  gelu(a,out,approximate);
  std::memcpy(const_cast<std::byte*>(a.raw_data()), out.raw_data(), (std::size_t)(a.dtype().itemsize * a.numel()));
}

void leaky_relu(const Series& a, Series& out, double negative_slope) {
  check_real(a, "leaky_relu");
  const float ns = (float)negative_slope;
  switch (a.scalar_type()) {
    case ScalarType::Float64:
      unary_apply<double>(a, out, [&](double x){ return x >= 0 ? x : x*negative_slope; });
      return;
    case ScalarType::Float32:
      unary_apply<float>(a, out, [&](float x){ return x >= 0 ? x : x*ns; });
      return;
    case ScalarType::Float16:
      unary_apply_convert<Float16, Float16>(a, out,
        [](Float16 x){ return float16_to_float(x); },
        [](float y){ return float16_from_float(y); },
        [&](float x){ return x >= 0 ? x : x*ns; });
      return;
    case ScalarType::BFloat16:
      unary_apply_convert<BFloat16, BFloat16>(a, out,
        [](BFloat16 x){ return bfloat16_to_float(x); },
        [](float y){ return bfloat16_from_float(y); },
        [&](float x){ return x >= 0 ? x : x*ns; });
      return;
    default: break;
  }
  throw_error("leaky_relu: dtype not implemented");
}

void leaky_relu_inplace(const Series& a, double negative_slope) {
  PLUSS_CHECK(a.is_contiguous(), "leaky_relu_inplace: requires contiguous");
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type());
  leaky_relu(a,out,negative_slope);
  std::memcpy(const_cast<std::byte*>(a.raw_data()), out.raw_data(), (std::size_t)(a.dtype().itemsize * a.numel()));
}

} // namespace pluss::codem::native::cpu
