// Measure the public operation, including automatic promotion and allocation.
// Record rejected combinations separately. A rejected operation is not a timing.
#include <pluss/pluss.h>
#include "CodeM/core/OpsInternal.h"
#include <string_view>
#include <algorithm>
#include <array>
#include <chrono>
#include <complex>
#include <iostream>
#include <vector>

using D=pluss::ScalarType;
using S=pluss::Series;
using Z=std::complex<double>;

struct Entry { const char* name; S (*op)(const S&); };
const Entry operations[]={
  {"add",[](const S& a){return a.add(a);}},
  {"mul",[](const S& a){return a.mul(a);}},
  {"sum",[](const S& a){return a.sum();}},
  {"mean",[](const S& a){return a.mean();}},
  {"amin",[](const S& a){return a.amin();}},
  {"amax",[](const S& a){return a.amax();}},
  {"sqrt",[](const S& a){return a.sqrt();}},
  {"exp",[](const S& a){return a.exp();}},
  {"log",[](const S& a){return a.log();}},
  {"sin",[](const S& a){return a.sin();}},
  {"cos",[](const S& a){return a.cos();}},
  {"tanh",[](const S& a){return a.tanh();}},
  {"relu",[](const S& a){return a.relu();}},
  {"sigmoid",[](const S& a){return a.sigmoid();}},
  {"softmax",[](const S& a){return a.softmax(1);}},
  {"log_softmax",[](const S& a){return a.log_softmax(1);}},
};
// A separate capability sweep leaves the fixed timing workload comparable.
// Unsupported operations are reported explicitly and never counted as wins.
namespace ops=pluss::codem::ops_internal;
const Entry additional[]={
  {"sub",[](const S& a){return a.sub(a);}},
  {"eq",[](const S& a){return a.eq(a);}},
  {"ne",[](const S& a){return a.ne(a);}},
  {"lt",[](const S& a){return a.lt(a);}},
  {"le",[](const S& a){return a.le(a);}},
  {"gt",[](const S& a){return a.gt(a);}},
  {"ge",[](const S& a){return a.ge(a);}},
  {"minimum",[](const S& a){return a.minimum(a);}},
  {"maximum",[](const S& a){return a.maximum(a);}},
  {"logical_and",[](const S& a){return a.logical_and(a);}},
  {"logical_or",[](const S& a){return a.logical_or(a);}},
  {"logical_xor",[](const S& a){return a.logical_xor(a);}},
  {"bitwise_and",[](const S& a){return a.bitwise_and(a);}},
  {"bitwise_or",[](const S& a){return a.bitwise_or(a);}},
  {"bitwise_xor",[](const S& a){return a.bitwise_xor(a);}},
  {"abs",[](const S& a){return a.abs();}},
  {"tan",[](const S& a){return a.tan();}},
  {"sinh",[](const S& a){return a.sinh();}},
  {"cosh",[](const S& a){return a.cosh();}},
  {"asin",[](const S& a){return a.asin();}},
  {"acos",[](const S& a){return a.acos();}},
  {"atan",[](const S& a){return a.atan();}},
  {"asinh",[](const S& a){return a.asinh();}},
  {"acosh",[](const S& a){return a.acosh();}},
  {"atanh",[](const S& a){return a.atanh();}},
  {"erf",[](const S& a){return a.erf();}},
  {"erfc",[](const S& a){return a.erfc();}},
  {"lgamma",[](const S& a){return a.lgamma();}},
  {"log1p",[](const S& a){return a.log1p();}},
  {"expm1",[](const S& a){return a.expm1();}},
  {"floor",[](const S& a){return a.floor();}},
  {"ceil",[](const S& a){return a.ceil();}},
  {"round",[](const S& a){return a.round();}},
  {"trunc",[](const S& a){return a.trunc();}},
  {"reciprocal",[](const S& a){return a.reciprocal();}},
  {"elu",[](const S& a){return a.elu();}},
  {"celu",[](const S& a){return a.celu();}},
  {"selu",[](const S& a){return a.selu();}},
  {"hardsigmoid",[](const S& a){return a.hardsigmoid();}},
  {"hardswish",[](const S& a){return a.hardswish();}},
  {"mish",[](const S& a){return a.mish();}},
  {"rrelu",[](const S& a){return a.rrelu();}},
  {"isnan",[](const S& a){return a.isnan();}},
  {"isinf",[](const S& a){return a.isinf();}},
  {"isfinite",[](const S& a){return a.isfinite();}},
  {"logical_not",[](const S& a){return a.logical_not();}},
  {"bitwise_not",[](const S& a){return a.bitwise_not();}},
  {"real",[](const S& a){return a.real();}},
  {"imag",[](const S& a){return a.imag();}},
  {"conj",[](const S& a){return a.conj();}},
  {"angle",[](const S& a){return a.angle();}},
  {"rsqrt",[](const S& a){return ops::rsqrt(a);}},
  {"log2",[](const S& a){return ops::log2(a);}},
  {"log10",[](const S& a){return ops::log10(a);}},
  {"exp2",[](const S& a){return ops::exp2(a);}},
  {"cbrt",[](const S& a){return ops::cbrt(a);}},
  {"square",[](const S& a){return ops::square(a);}},
  {"neg",[](const S& a){return ops::neg(a);}},
  {"digamma",[](const S& a){return ops::digamma(a);}},
  {"softplus",[](const S& a){return ops::softplus(a);}},
  {"silu",[](const S& a){return ops::silu(a);}},
  {"gelu",[](const S& a){return ops::gelu(a);}},
  {"leaky_relu",[](const S& a){return ops::leaky_relu(a);}},
  {"signbit",[](const S& a){return ops::signbit(a);}},
  {"atan2",[](const S& a){return ops::atan2(a,a);}},
  {"hypot",[](const S& a){return ops::hypot(a,a);}},
  {"logaddexp",[](const S& a){return ops::logaddexp(a,a);}},
  {"logaddexp2",[](const S& a){return ops::logaddexp2(a,a);}},
  {"xlogy",[](const S& a){return ops::xlogy(a,a);}},
  {"var",[](const S& a){return a.var(1,false);}},
  {"std",[](const S& a){return a.std(1,false);}},
  {"argmin",[](const S& a){return a.argmin(1,false);}},
  {"argmax",[](const S& a){return a.argmax(1,false);}},
  {"min_pair",[](const S& a){return a.min_pair(1,false).first;}},
  {"max_pair",[](const S& a){return a.max_pair(1,false).first;}},
  {"all",[](const S& a){return a.all(1,false);}},
  {"any",[](const S& a){return a.any(1,false);}},
  {"cumsum",[](const S& a){return a.cumsum(1,false);}},
  {"cumprod",[](const S& a){return a.cumprod(1,false);}},
  {"div",[](const S& a){return a.div(a.add(1.));}},
  {"pow",[](const S& a){return a.pow(2.);}},
  {"threshold",[](const S& a){return a.threshold(1.,0.);}},
  {"logsumexp",[](const S& a){return ops::logsumexp(a,1);}},
  {"prod",[](const S& a){return ops::prod(a,1);}},
  {"where",[](const S& a){return a.where(a.eq(a),a);}},
  {"masked_select",[](const S& a){return a.masked_select(a.eq(a));}},
  {"transpose_add",[](const S& a){return a.transpose(0,1).add(a.transpose(0,1));}},
  {"broadcast_mul",[](const S& a){return a.mul(a.select(0,0));}},
};
int main(int argc,char** argv) {
  const bool extended=argc==2 && std::string_view(argv[1])=="--extended";
  if (argc!=1 && !extended) return 2;
  std::vector<Entry> selected(std::begin(operations),std::end(operations));
  if (extended) selected.insert(selected.end(),std::begin(additional),std::end(additional));
  const int rows=extended?33:256,cols=extended?65:257;
  std::vector<double> real(rows*cols);
  std::vector<Z> complex(rows*cols);
  for (int i=0;i<rows*cols;++i) {
    real[i]=extended ? 1+(i%65==0) : 1+i%2;
    complex[i]={real[i],(i%3-1)*.5};
  }
  using Clock=std::chrono::steady_clock;
  std::cout<<"input,operation,output,median_us,real,imag\n";
  for (auto d:{D::Bool,D::UInt8,D::UInt16,D::UInt32,D::UInt64,D::Int8,D::Int16,D::Int32,D::Int64,
               D::Float8E4M3FN,D::Float8E5M2,D::Float16,D::BFloat16,D::Float32,D::Float64,D::Complex64,D::Complex128}) {
    bool is_complex=d==D::Complex64 || d==D::Complex128;
    auto a=(is_complex ? pluss::make_series(complex) : pluss::make_series(real)).to(d).reshape({rows,cols});
    if (d==D::Bool) a=pluss::make_series(real).gt(1.).reshape({rows,cols});
    std::cout.precision(17);
    for (auto [name,op]:selected) {
      std::cout<<dtype_of(d).name<<','<<name<<',';
      S y=pluss::series::undefined();
      try { y=op(a); }
      catch (const std::exception& e) {
        std::cerr<<dtype_of(d).name<<' '<<name<<' '<<e.what()<<'\n';
        std::cout<<"rejected,,,\n";
        continue;
      }
      std::array<double,7> times;
      for (auto& time:times) {
        auto start=Clock::now();
        auto r=op(a);
        time=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
      }
      std::sort(times.begin(),times.end());
      const auto value=y.to(D::Complex128).host<Z>().front();
      std::cout<<dtype_of(y.scalar_type()).name<<','<<times[3]<<','<<value.real()<<','<<value.imag()<<'\n';
    }
  }
}
