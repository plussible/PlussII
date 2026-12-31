#include "AxisBlocks.h"
#include "CodeM/core/Float8.h"
#include "CodeM/native/cpu/CumKernels.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/Complex.h"
#include <vector>

namespace pluss::codem::native::cpu {

static std::int64_t norm_dim(std::int64_t dim, std::int64_t nd) {
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "cum: dim out of range");
  return dim;
}

static void outer_reduce_inner(const Series& a, std::int64_t dim, std::int64_t& outer, std::int64_t& reduce, std::int64_t& inner) {
  auto sz = a.sizes();
  const std::int64_t nd = (std::int64_t)sz.size();
  dim = norm_dim(dim, nd);
  outer = 1; for (std::int64_t i=0;i<dim;++i) outer *= sz[(size_t)i];
  reduce = sz[(size_t)dim];
  inner = 1; for (std::int64_t i=dim+1;i<nd;++i) inner *= sz[(size_t)i];
}

// Narrow inputs accumulate in FP32. Signed integers use unsigned intermediates
// so wrapping arithmetic never invokes signed overflow.
template<bool Product,class T,class Load,class Store>
static void scan(const Series& a,Series& out,std::int64_t outer,std::int64_t width,
                 std::int64_t inner,Load load,Store store) {
  if (!a.numel()) return;
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  auto* y=reinterpret_cast<T*>(out.raw_data());
  using Acc=decltype(load(T{}));
  auto combine=[](Acc u,Acc v) {
    if constexpr (Product) return u*v;
    else return u+v;
  };
  axis_blocks(outer,width,inner,[&](auto base,auto,auto n) {
    if (n==1) {
      Acc acc=load(x[base]);
      y[base]=x[base];
      for (std::int64_t k=1;k<width;++k) {
        const auto i=base+k*inner;
        acc=combine(acc,load(x[i]));
        y[i]=store(acc);
      }
      return;
    }
    Acc lanes[axis_lanes];
    for (std::int64_t j=0;j<n;++j) {
      lanes[j]=load(x[base+j]);
      y[base+j]=x[base+j];
    }
    for (std::int64_t k=1;k<width;++k) {
      const auto start=base+k*inner;
      for (std::int64_t j=0;j<n;++j) {
        lanes[j]=combine(lanes[j],load(x[start+j]));
        y[start+j]=store(lanes[j]);
      }
    }
  });
}

template<bool Product>
static void dispatch_scan(const Series& a,std::int64_t dim,Series& out) {
  PLUSS_CHECK(a.is_contiguous() && out.is_contiguous() && a.scalar_type()==out.scalar_type(),"scan: incompatible storage");
  std::int64_t outer,width,inner;
  outer_reduce_inner(a,dim,outer,width,inner);
  auto identity=[](auto v){return v;};
  auto run=[&]<class T>(T,auto load,auto store) {
    scan<Product,T>(a,out,outer,width,inner,load,store);
  };
  switch (a.scalar_type()) {
    case ScalarType::Float64: return run(double{},identity,identity);
    case ScalarType::Float32: return run(float{},identity,identity);
    case ScalarType::Float16: return run(Float16{},float16_to_float,float16_from_float);
    case ScalarType::BFloat16: return run(BFloat16{},bfloat16_to_float,bfloat16_from_float);
    case ScalarType::Float8E4M3FN: return run(Float8E4M3FN{},float8e4m3fn_to_float,float8e4m3fn_from_float);
    case ScalarType::Float8E5M2: return run(Float8E5M2{},float8e5m2_to_float,float8e5m2_from_float);
    case ScalarType::Complex128: return run(Complex128{},identity,identity);
    case ScalarType::Complex64: return run(Complex64{},identity,identity);
    case ScalarType::UInt64: return run(std::uint64_t{},identity,identity);
    case ScalarType::Int64: return run(std::int64_t{},[](auto x){return std::uint64_t(x);},[](auto x){return std::int64_t(x);});
    case ScalarType::Int32: return run(std::int32_t{},[](auto x){return std::uint32_t(x);},[](auto x){return std::int32_t(x);});
    default: throw_error("scan: expected promoted integer or floating storage");
  }
}

void cumsum_dim(const Series& a,std::int64_t dim,Series& out) {
  dispatch_scan<false>(a,dim,out);
}
void cumprod_dim(const Series& a,std::int64_t dim,Series& out) {
  dispatch_scan<true>(a,dim,out);
}
} // namespace pluss::codem::native::cpu
