#pragma once
#include "CodeM/core/Half.h"
#include "CodeM/core/Complex.h"
#include "CodeM/native/cpu/CpuDispatch.h"

#include <array>
#include <type_traits>

namespace pluss::codem::native::cpu::typed {

// Same-width integer addition is modular. Use unsigned operands even for
// signed storage so overflow never depends on compiler optimizations.
template<class T, bool mask=false>
inline void add_loop(const T* x,const T* y,T* z,std::int64_t n) {
  for (std::int64_t i=0;i<n;++i) {
    if constexpr (mask) z[i]=(x[i]!=0)&(y[i]!=0);
    else if constexpr (std::is_integral_v<T>) {
      using U=std::make_unsigned_t<T>;
      z[i]=static_cast<T>(U(x[i])+U(y[i]));
    } else if constexpr (std::is_same_v<T,Float16>)
      z[i]=float16_from_float(float16_to_float(x[i])+float16_to_float(y[i]));
    else if constexpr (std::is_same_v<T,BFloat16>)
      z[i]=bfloat16_from_float(bfloat16_to_float(x[i])+bfloat16_to_float(y[i]));
    else if constexpr (std::is_same_v<T,Float8E4M3FN>)
      z[i]=float8e4m3fn_from_float(float8e4m3fn_to_float(x[i])+float8e4m3fn_to_float(y[i]));
    else if constexpr (std::is_same_v<T,Float8E5M2>)
      z[i]=float8e5m2_from_float(float8e5m2_to_float(x[i])+float8e5m2_to_float(y[i]));
    else z[i]=x[i]+y[i];
  }
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<class T,bool mask>
__attribute__((target("avx2")))
void add_avx2(const T* a,const T* b,T* out,std::int64_t n) {
  add_loop<T,mask>(a,b,out,n);
}
template<class T,bool mask>
__attribute__((target("avx512f")))
void add_avx512(const T* a,const T* b,T* out,std::int64_t n) {
  add_loop<T,mask>(a,b,out,n);
}
#endif

template<class T>
void complex_add(const T* x,const T* y,T* z,std::int64_t n) {
  using R=typename T::value_type;
  const auto& ops=dispatch::arithmetic();
  const auto* a=reinterpret_cast<const R*>(x);
  const auto* b=reinterpret_cast<const R*>(y);
  auto* dst=reinterpret_cast<R*>(z);
  if constexpr (sizeof(R)==4) ops.f32.add(a,b,dst,2*n);
  else ops.f64.add(a,b,dst,2*n);
}

template<class T,bool mask=false>
inline dispatch::Binary<T> select() {
  const auto& ops=dispatch::arithmetic();
  if constexpr (std::is_same_v<T,float>) return ops.f32.add;
  if constexpr (std::is_same_v<T,double>) return ops.f64.add;
  if constexpr (std::is_same_v<T,Complex64> || std::is_same_v<T,Complex128>) return complex_add<T>;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
  if (ops.selected.route==dispatch::Route::Avx512) return add_avx512<T,mask>;
  if (ops.selected.route==dispatch::Route::Avx2) return add_avx2<T,mask>;
#endif
  return add_loop<T,mask>;
}
} // namespace pluss::codem::native::cpu::typed
