#include "ComplexExtrema.h"
#include "CodeM/core/Float8.h"
#include "CodeM/native/cpu/CompareOps.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/SeriesIterator.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/Complex.h"
#include <algorithm>
#include <cstdint>

namespace pluss::codem::native::cpu {

static bool fast_contiguous_cmp_ok_(const Series& a, const Series& b, const Series& out) {
  const bool same_ab = a.sizes().size() == b.sizes().size() &&
                       std::equal(a.sizes().begin(), a.sizes().end(), b.sizes().begin());
  const bool same_ao = a.sizes().size() == out.sizes().size() &&
                       std::equal(a.sizes().begin(), a.sizes().end(), out.sizes().begin());
  return a.is_contiguous() && b.is_contiguous() && out.is_contiguous() &&
         a.numel() == b.numel() && a.numel() == out.numel() &&
         same_ab && same_ao;
}

template <class T, class Pred>
static void cmp_contiguous_fast_(const Series& a, const Series& b, const Series& out, Pred&& pred) {
  auto* outp = reinterpret_cast<std::uint8_t*>(const_cast<std::byte*>(out.raw_data()));
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  const auto* bp = reinterpret_cast<const T*>(b.raw_data());
  const auto n = out.numel();
  pluss::msharp::parallel_for(0,n,1LL<<17,[&](auto first, auto last) {
    for (auto i=first;i<last;++i) outp[i] = pred(ap[i],bp[i]);
  });
}

template <class T, class Pred>
static void cmp_loop(const Series& a, const Series& b, const Series& out, Pred&& pred) {
  if (fast_contiguous_cmp_ok_(a, b, out)) {
    cmp_contiguous_fast_<T>(a, b, out, pred);
    return;
  }
  SeriesIterator it = SeriesIterator::binary(a, b, out);
  auto* outp = reinterpret_cast<std::uint8_t*>(const_cast<std::byte*>(out.raw_data()));
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  const auto* bp = reinterpret_cast<const T*>(b.raw_data());
  it.for_each_run([&](auto at, auto ao, auto bo, auto n, auto sa, auto sb) {
    const T* x = ap + ao;
    const T* y = bp + bo;
    auto* dst = outp + at;
    if (sa == 1 && sb == 1) {
      for (std::int64_t i=0;i<n;++i) dst[i] = pred(x[i], y[i]);
    } else if (sa == 1 && sb == 0) {
      const T held = *y;
      for (std::int64_t i=0;i<n;++i) dst[i] = pred(x[i], held);
    } else if (sa == 0 && sb == 1) {
      const T held = *x;
      for (std::int64_t i=0;i<n;++i) dst[i] = pred(held, y[i]);
    } else {
      for (std::int64_t i=0;i<n;++i) dst[i] = pred(x[i*sa], y[i*sb]);
    }
  });
}

// Magnitude bits increase monotonically for these encodings. Negating
// the magnitude for a negative operand merges signed zeros automatically.
// Only != is true for NaNs, independently of their payload and sign.
template<class T, int LastNumber, class Pred>
static void compare_narrow(const Series& a,const Series& b,const Series& out,Pred pred) {
  constexpr int sign=1 << (sizeof(T)*8-1);
  const bool unordered=pred(0,1) && pred(1,0);
  cmp_loop<T>(a,b,out,[=](T x,T y) {
    const int u=x.x & (sign-1), v=y.x & (sign-1);
    const bool result=pred((x.x & sign) ? -u : u,(y.x & sign) ? -v : v);
    return (u>LastNumber || v>LastNumber) ? unordered : result;
  });
}

template <class Pred>
static void dispatch_cmp(const Series& a, const Series& b, const Series& out, Pred&& pred, const char* name) {
  PLUSS_CHECK(out.scalar_type() == ScalarType::Bool, "compare: out must be Bool");
  // Equality has its own componentwise path. Only order predicates reach
  // this branch. NaNs are unordered, including for non-strict comparisons.
  auto ordered=[&](auto x,auto y) {
    const double left=radius_squared(x),right=radius_squared(y);
    return !std::isnan(left) && !std::isnan(right) && pred(complex_order(x,y,left,right),0);
  };
  switch (a.scalar_type()) {
    case ScalarType::Complex64: return cmp_loop<Complex64>(a,b,out,ordered);
    case ScalarType::Complex128: return cmp_loop<Complex128>(a,b,out,ordered);
    case ScalarType::Float64: cmp_loop<double>(a, b, out, pred); return;
    case ScalarType::Float32: cmp_loop<float>(a, b, out, pred); return;
    case ScalarType::Float16: return compare_narrow<Float16,0x7c00>(a,b,out,pred);
    case ScalarType::Float8E4M3FN: return compare_narrow<Float8E4M3FN,0x7e>(a,b,out,pred);
    case ScalarType::Float8E5M2: return compare_narrow<Float8E5M2,0x7c>(a,b,out,pred);
    case ScalarType::BFloat16: return compare_narrow<BFloat16,0x7f80>(a,b,out,pred);
    case ScalarType::Int64: cmp_loop<std::int64_t>(a, b, out, pred); return;
    case ScalarType::Int32: cmp_loop<std::int32_t>(a, b, out, pred); return;
    case ScalarType::Int16: cmp_loop<std::int16_t>(a, b, out, pred); return;
    case ScalarType::Int8:  cmp_loop<std::int8_t>(a, b, out, pred); return;
    case ScalarType::UInt64: cmp_loop<std::uint64_t>(a, b, out, pred); return;
    case ScalarType::UInt32: cmp_loop<std::uint32_t>(a, b, out, pred); return;
    case ScalarType::UInt16: cmp_loop<std::uint16_t>(a, b, out, pred); return;
    case ScalarType::UInt8:  cmp_loop<std::uint8_t>(a, b, out, pred); return;
    case ScalarType::Bool:   cmp_loop<std::uint8_t>(a, b, out, pred); return;
    default: break;
  }
  throw_error(std::string(name) + ": dtype not implemented");
}

static void cmp_complex_eq_ne_(const Series& a, const Series& b, const Series& out, bool eq_mode) {
  PLUSS_CHECK(out.scalar_type() == ScalarType::Bool, "compare: out must be Bool");
  const bool is_c64 = a.scalar_type() == ScalarType::Complex64;
  PLUSS_CHECK(is_c64 || a.scalar_type() == ScalarType::Complex128, "compare: expected complex dtype");

  if (fast_contiguous_cmp_ok_(a, b, out)) {
    auto* outp = reinterpret_cast<std::uint8_t*>(const_cast<std::byte*>(out.raw_data()));
    const auto n = out.numel();
    if (is_c64) {
      const auto* ap = reinterpret_cast<const Complex64*>(a.raw_data());
      const auto* bp = reinterpret_cast<const Complex64*>(b.raw_data());
      for (std::int64_t i = 0; i < n; ++i) {
        const bool same = (ap[i] == bp[i]);
        outp[i] = (eq_mode ? same : !same) ? 1 : 0;
      }
    } else {
      const auto* ap = reinterpret_cast<const Complex128*>(a.raw_data());
      const auto* bp = reinterpret_cast<const Complex128*>(b.raw_data());
      for (std::int64_t i = 0; i < n; ++i) {
        const bool same = (ap[i] == bp[i]);
        outp[i] = (eq_mode ? same : !same) ? 1 : 0;
      }
    }
    return;
  }

  SeriesIterator it = SeriesIterator::binary(a, b, out);
  auto* outp = reinterpret_cast<std::uint8_t*>(const_cast<std::byte*>(out.raw_data()));
  if (is_c64) {
    const auto* ap = reinterpret_cast<const Complex64*>(a.raw_data());
    const auto* bp = reinterpret_cast<const Complex64*>(b.raw_data());
    it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t bo, std::int64_t) {
      const bool same = (ap[ao] == bp[bo]);
      outp[lin] = (eq_mode ? same : !same) ? 1 : 0;
    });
  } else {
    const auto* ap = reinterpret_cast<const Complex128*>(a.raw_data());
    const auto* bp = reinterpret_cast<const Complex128*>(b.raw_data());
    it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t bo, std::int64_t) {
      const bool same = (ap[ao] == bp[bo]);
      outp[lin] = (eq_mode ? same : !same) ? 1 : 0;
    });
  }
}

void eq(const Series& a, const Series& b, const Series& out) {
  if (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128) {
    cmp_complex_eq_ne_(a, b, out, /*eq_mode=*/true);
    return;
  }
  dispatch_cmp(a,b,out,[](auto x, auto y){return x==y;}, "eq");
}
void ne(const Series& a, const Series& b, const Series& out) {
  if (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128) {
    cmp_complex_eq_ne_(a, b, out, /*eq_mode=*/false);
    return;
  }
  dispatch_cmp(a,b,out,[](auto x, auto y){return x!=y;}, "ne");
}
void lt(const Series& a, const Series& b, const Series& out) { dispatch_cmp(a,b,out,[](auto x, auto y){return x< y;}, "lt"); }
void le(const Series& a, const Series& b, const Series& out) { dispatch_cmp(a,b,out,[](auto x, auto y){return x<=y;}, "le"); }
void gt(const Series& a, const Series& b, const Series& out) { dispatch_cmp(a,b,out,[](auto x, auto y){return x> y;}, "gt"); }
void ge(const Series& a, const Series& b, const Series& out) { dispatch_cmp(a,b,out,[](auto x, auto y){return x>=y;}, "ge"); }

} // namespace
