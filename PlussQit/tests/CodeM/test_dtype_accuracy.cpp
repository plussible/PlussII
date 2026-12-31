#include <pluss/pluss.h>
#include "CodeM/core/SeriesIterator.h"
#include "CodeM/core/OpsInternal.h"
#include "CodeM/native/cpu/TypedArithmetic.h"
#include <complex>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <iostream>
#include <vector>

using D=pluss::ScalarType;
void check(bool ok,const char* msg) { if (!ok) throw std::runtime_error(msg); }

template<class T>
void adjacent() {
  auto hi=std::numeric_limits<T>::max();
  auto lo=std::numeric_limits<T>::lowest();
  auto a=pluss::make_series(std::vector<T>{T(hi-1),hi,lo,hi}).reshape({2,2});
  auto p=a.softmax(1).template host<float>();
  auto l=a.log_softmax(1).template host<float>();
  check(std::abs(p[0]-1./(1+std::exp(1.)))<1e-6 && p[3]==1,"integer shift");
  check(std::abs(l[0]-std::log(p[0]))<1e-6 && std::isfinite(l[2]),"integer log shift");
  check(a.transpose(0,1).softmax(0).template host<float>()[0]==p[0],"strided shift");
}

template<class R>
void complex_math() {
  using C=std::complex<R>;
  R hi=std::numeric_limits<R>::max();
  auto m=pluss::make_series(std::vector<C>{{hi,-hi},{hi,-hi}});
  check(m.mean().template item<C>()==C(hi,-hi),"complex mean overflow");
  check(m.mean(0,false).template item<C>()==C(hi,-hi),"complex axis overflow");
  auto a=pluss::make_series(std::vector<C>{{1,2},{-1,2},{-4,-0.},{-4,0.}}).reshape({2,2});
  auto x=a.transpose(0,1);
  auto values=x.template host<C>();
  auto verify=[&](const pluss::Series& y,auto ref) {
    const auto actual=y.host<C>();
    for (std::size_t i=0;i<values.size();++i) {
      auto expected=ref(values[i]);
      check(std::abs(actual[i]-expected)<=8*std::numeric_limits<R>::epsilon()*(1+std::abs(expected)),"complex unary");
      if (expected.imag()!=0) check(std::signbit(actual[i].imag())==std::signbit(expected.imag()),"complex branch cut");
    }
  };
  verify(x.sqrt(),[](C z){return std::sqrt(z);});
  verify(x.log(),[](C z){return std::log(z);});
  verify(x.sin(),[](C z){return std::sin(z);});
  verify(x.cos(),[](C z){return std::cos(z);});
  verify(x.exp(),[](C z){return std::exp(z);});
  verify(x.tanh(),[](C z){return std::tanh(z);});
  check(a.mean(0,true).template host<C>()[0]==C(-1.5,1),"complex column mean");
}

namespace {
using namespace pluss::codem;
namespace typed = pluss::codem::native::cpu::typed;

template<class T, typed::Op op>
void compare_span(const std::vector<T>& a, const std::vector<T>& b) {
  std::vector<T> z(a.size());
  typed::select<T,op>()(a.data(),b.data(),z.data(),a.size());
  for (std::size_t i=0; i<a.size(); ++i) {
    auto ref = typed::scalar<T,op>(a[i],b[i]);
    if constexpr (std::is_same_v<T,Float16>) {
      if (std::isnan(float16_to_float(ref)) && std::isnan(float16_to_float(z[i]))) continue;
    }
    check(z[i].x == ref.x,"typed span differs from scalar");
  }
}

template<class T>
void check_storage() {
  std::vector<T> a(65539), b(65539);
  for (unsigned i=0; i<a.size(); ++i) {
    using U = decltype(a[i].x);
    a[i].x = U(i);
    b[i].x = sizeof(T)==1 ? U(i>>8) : U(i*173+33);
  }
  compare_span<T,typed::Op::Add>(a,b);
  compare_span<T,typed::Op::Sub>(a,b);
  compare_span<T,typed::Op::Mul>(a,b);
}

template<class T, class Encode, class Decode>
void check_rounding(int max_code, Encode encode, Decode decode) {
  for (int i=0; i<=max_code; ++i) {
    using U = decltype(T{}.x);
    float f = decode(T{U(i)});
    check(encode(f).x == i, "finite roundtrip");
    check(encode(-f).x == (i | (1u << (8*sizeof(T)-1))), "negative roundtrip");
    if (i == max_code) continue;
    float next = decode(T{U(i+1)});
    const float mid = (f+next)*.5f;
    check(encode(mid).x == i+(i&1), "tie must round to even");
    check(encode(std::nextafter(mid,f)).x == i, "lower neighbor");
    check(encode(std::nextafter(mid,next)).x == i+1, "upper neighbor");
  }
}

template<class T>
void integer_spans() {
  std::vector<T> x(1031),y(x.size()),z(x.size());
  for (unsigned i=0;i<x.size();++i) {
    x[i]=T(131*i+73);
    y[i]=T(307*i+81);
  }
  auto verify=[&]<typed::Op op>() {
    typed::select<T,op>()(x.data()+1,y.data()+1,z.data()+1,x.size()-1);
    for (unsigned i=1;i<x.size();++i)
      check(z[i]==typed::scalar<T,op>(x[i],y[i]),"integer SIMD and tail");
  };
  verify.template operator()<typed::Op::Add>();
  verify.template operator()<typed::Op::Sub>();
  verify.template operator()<typed::Op::Mul>();
}

void arithmetic_accuracy() {
  integer_spans<std::int8_t>();
  integer_spans<std::uint8_t>();
  integer_spans<std::int16_t>();
  integer_spans<std::uint16_t>();
  std::vector<double> ramp(1031);
  for (unsigned i=0;i<ramp.size();++i) ramp[i]=int(i%256)-128;
  for (auto d:{D::Int8,D::Int16,D::Int32,D::Int64}) {
    auto z=pluss::make_series(ramp).to(d).relu().to(D::Float64).host<double>();
    for (unsigned i=0;i<z.size();++i) check(z[i]==std::max(0.,ramp[i]),"signed ReLU");
  }
  std::vector<std::uint8_t> lhs(65539),rhs(lhs.size()),dst(lhs.size());
  for (unsigned i=0;i<lhs.size();++i) {lhs[i]=std::uint8_t(i);rhs[i]=std::uint8_t(i>>8);}
  typed::select<std::uint8_t,typed::Op::Mask>()(lhs.data(),rhs.data(),dst.data(),lhs.size());
  for (unsigned i=0;i<lhs.size();++i) check(dst[i]==(lhs[i] && rhs[i]),"mask canonicalization");
  check_rounding<Float16>(0x7bff,float16_from_float,float16_to_float);
  check_rounding<Float8E4M3FN>(0x7e,float8e4m3fn_from_float,float8e4m3fn_to_float);
  check_rounding<Float8E5M2>(0x7b,float8e5m2_from_float,float8e5m2_to_float);
  check(float8e4m3fn_to_float({0x7e}) == 448 && float8e4m3fn_from_float(500).x==0x7e,"E4 range");
  check(float8e5m2_to_float({1}) == 0x1p-16f && float8e5m2_from_float(61440).x==0x7c,"E5 range");
  check(float16_from_float(65520).x==0x7c00, "half overflow tie");
  check_storage<Float16>();
  check_storage<BFloat16>();
  check_storage<Float8E4M3FN>();
  check_storage<Float8E5M2>();
  check(typed::scalar<std::uint16_t,typed::Op::Mul>(65535,65535)==1,"unsigned promotion");
  check(typed::scalar<std::int64_t,typed::Op::Sub>(INT64_MIN,1)==INT64_MAX,"signed subtraction");
  check(typed::scalar<std::int64_t,typed::Op::Mul>(INT64_MIN,-1)==INT64_MIN,"signed product");
  for (auto d:{D::UInt8,D::UInt16,D::UInt32,D::UInt64,D::Int8,D::Int16,D::Int32,D::Int64,
               D::Float8E4M3FN,D::Float8E5M2,D::Float16,D::BFloat16,D::Float32,D::Float64,D::Complex64,D::Complex128}) {
    auto x=pluss::make_series({2.,3.,4.,5.,6.,7.}).to(d).reshape({2,3}).transpose(0,1);
    auto y=pluss::make_series({1.,2.}).to(d);
    check(x.sub(y).to(D::Float64).host<double>()==std::vector<double>{1,3,2,4,3,5},"broadcast subtraction");
    check(x.mul(y).to(D::Float64).host<double>()==std::vector<double>{2,10,3,12,4,14},"broadcast multiplication");
    check(x.add(y).to(D::Float64).host<double>()==std::vector<double>{3,7,4,8,5,d == D::Float8E5M2 ? 8. : 9.},"broadcast addition");
  }
}
template<class R>
void dense_complex_math() {
  using C=std::complex<R>;
  using L=std::numeric_limits<R>;
  std::vector<C> z{{-4,-R(0)},{-4,R(0)},{-R(0),-R(0)},{0,0},{L::max(),L::max()},
                   {L::denorm_min(),L::min()},{L::infinity(),1},{L::quiet_NaN(),2}};
  for (int i=0;i<32771;++i) z.emplace_back(R(i%257-128)/7,R(i%131-65)/13);
  auto a=pluss::make_series(z);
  auto y=a.sqrt().template host<C>();
  auto verify=[&](const pluss::Series& out,auto ref,const char* name) {
    auto values=out.host<C>();
    for (std::size_t i=8;i<z.size();++i) {
      C expected=ref(z[i]);
      check(values[i]==expected || std::abs(values[i]-expected)<=12*L::epsilon()*(1+std::abs(expected)),name);
    }
  };
  verify(a.sigmoid(),[](C v){return C(1)/(C(1)+std::exp(-v));},"dense complex sigmoid");
  verify(a.exp(),[](C v){return std::exp(v);},"dense complex exp");
  verify(a.log(),[](C v){return std::log(v);},"dense complex log");
  verify(a.sin(),[](C v){return std::sin(v);},"dense complex sin");
  verify(a.cos(),[](C v){return std::cos(v);},"dense complex cos");
  verify(a.tanh(),[](C v){return std::tanh(v);},"dense complex tanh");
  auto close=[](R a,R b) {
    if (std::isnan(b)) return std::isnan(a);
    if (std::signbit(a)!=std::signbit(b)) return false;
    if (a==b) return true;
    return std::isfinite(a) && std::isfinite(b) && std::abs(a-b)<=4*L::epsilon()*std::abs(b);
  };
  for (std::size_t i=0;i<z.size();++i) {
    C ref=std::sqrt(z[i]);
    // Some standard libraries implement complex sqrt in polar form.
    // A tiny residual on the real axis is relative to the entire root.
    if (std::isfinite(std::abs(ref)) && std::abs(y[i]-ref)<=4*L::epsilon()*std::abs(ref) &&
        std::signbit(y[i].imag())==std::signbit(z[i].imag())) continue;
    if (!close(y[i].real(),ref.real()) || !close(y[i].imag(),ref.imag())) {
      std::cerr<<"input "<<z[i]<<" actual "<<y[i]<<" reference "<<ref<<std::endl;
      throw std::runtime_error("dense complex sqrt");
    }
  }
}

template<class T>
void narrow_accuracy(D dtype, float (*decode)(T), T (*encode)(float)) {
  std::vector<float> values(65539);
  for (unsigned i=0;i<values.size();++i) values[i]=decode(T{static_cast<std::uint16_t>(i)});
  auto a=pluss::make_series(values).to(dtype);
  auto verify=[&](const pluss::Series& result,auto reference,const char* name) {
    check(result.scalar_type()==dtype,name);
    auto y=result.to(D::Float32).host<float>();
    for (std::size_t i=0;i<values.size();++i) {
      const float ref=decode(encode(float(reference(double(values[i])))));
      if (std::isnan(ref) && std::isnan(y[i])) continue;
      const int diff=std::abs(int(encode(y[i]).x)-int(encode(ref).x));
      check(std::isfinite(ref)==std::isfinite(y[i]) && diff<=1,name);
    }
  };
  verify(a.sqrt(),[](double v){return std::sqrt(v);},"narrow sqrt");
  verify(a.exp(),[](double v){return std::exp(v);},"narrow exp");
  verify(a.log(),[](double v){return std::log(v);},"narrow log");
  verify(a.sin(),[](double v){return std::sin(v);},"narrow sin");
  verify(a.cos(),[](double v){return std::cos(v);},"narrow cos");
  verify(a.tanh(),[](double v){return std::tanh(v);},"narrow tanh");
  verify(a.relu(),[](double v){return v<=0 ? 0. : v;},"narrow relu");
  verify(a.sigmoid(),[](double v){double z=std::exp(-std::abs(v));return (v<0?z:1.)/(1+z);},"narrow sigmoid");
  check(std::isnan(a.amax().to(D::Float32).item<float>()) &&
        std::isnan(a.amin().to(D::Float32).item<float>()),"narrow NaN extrema");
  auto ones=pluss::series::ones({3,17},dtype);
  ones.tracks_slope_(true);
  (ones.sqrt()+ones.sigmoid()+ones.relu()).sum().reverse();
  for (auto g:ones.sensitivity().to(D::Float32).host<float>())
    check(std::abs(g-1.696612f)<.01f,"narrow gradient");
  auto view=ones.transpose(0,1);
  for (auto v:view.sigmoid().to(D::Float32).host<float>())
    check(std::abs(v-.731f)<.003f,"strided sigmoid");
  auto zeros=pluss::make_series(std::vector<float>{-0.f,0.f,-0.f,0.f}).to(dtype);
  check(std::signbit(zeros.amax().to(D::Float32).item<float>()) &&
        std::signbit(zeros.amin().to(D::Float32).item<float>()),"zero tie");
  float inf=std::numeric_limits<float>::infinity();
  auto exceptional=pluss::make_series(std::vector<float>{-inf,-inf,inf,0.f}).to(dtype).reshape({2,2});
  for (float v:exceptional.softmax(1).to(D::Float32).host<float>())
    check(std::isnan(v),"nonfinite row");
  for (int width:{2,257,8192,8193}) {
    std::vector<float> row(5*width);
    for (int i=0;i<5*width;++i) row[i]=float(i%17-8);
    auto r=pluss::make_series(row).reshape({5,width}).to(dtype);
    auto p=r.softmax(1).to(D::Float32).host<float>();
    auto l=r.log_softmax(1).to(D::Float32).host<float>();
    for (int k=0;k<5*width;k+=width) {
      double sum=0;
      for (int j=0;j<width;++j) sum+=std::exp(double(row[k+j]));
      for (int j=0;j<width;++j) {
        double logp=row[k+j]-std::log(sum);
        check(std::abs(int(encode(p[k+j]).x)-int(encode(float(std::exp(logp))).x))<=1,"narrow softmax");
        check(std::abs(int(encode(l[k+j]).x)-int(encode(float(logp)).x))<=1,"narrow log softmax");
      }
    }
  }
}

template<class R>
void complex_order_and_activation() {
  using C=std::complex<R>;
  using L=std::numeric_limits<R>;
  auto series=[](std::vector<C> v) {return pluss::make_series(v);};
  auto z=series({{3,4},{-6,0},{0,-5},{-3,4},{0,5},{5,0}}).reshape({2,3});
  auto pair=pluss::make_series(std::vector<C>{{1,2},{3,6}}).reshape({1,2});
  check(pair.var(false).template item<R>()==R(5) &&
        pair.var(1,true).template host<R>().front()==R(10),"complex variance");
  check(std::abs(pair.std(false).template item<R>()-std::sqrt(R(5)))<8*L::epsilon(),"complex std");
  const auto cube=pair.cbrt().template host<C>().front();
  check(std::abs(cube*cube*cube-C(1,2))<32*L::epsilon(),"complex cube root");
  check(std::abs(pair.exp2().template host<C>().front()-std::exp(C(1,2)*std::log(R(2))))<16*L::epsilon(),"complex exp2");
  check(z.argmax().template item<std::int64_t>()==1 && z.argmin().template item<std::int64_t>()==2,
        "complex index order");
  auto large=series({{1000,-.5}});
  auto logs1=pluss::codem::ops_internal::logaddexp(large,large).template host<C>().front();
  auto logs2=pluss::codem::ops_internal::logaddexp2(large,large).template host<C>().front();
  check(std::abs(logs1-C(1000+std::log(2.),-.5))<2048*L::epsilon() &&
        std::abs(logs2-C(1001,-.5))<2048*L::epsilon(),"stable complex log addition");
  auto left=series({{3,4},{0,5},{0,0}});
  auto right=series({{0,5},{0,5},{1,0}});
  check(left.lt(right).to(D::Int64).template host<std::int64_t>()==std::vector<std::int64_t>{1,0,1},
        "complex comparisons");
  left.tracks_slope_(true);
  auto maxv=left.maximum(right);
  check(maxv.template host<C>()==right.template host<C>(),"complex maximum");
  maxv.real().sum().reverse();
  check(left.sensitivity().template host<C>()==std::vector<C>{{0,0},{.5,0},{0,0}},"complex maximum gradient");
  auto winners=z.max_pair(1,false);
  check(winners.first.template host<C>()==z.amax(1,false).template host<C>() &&
        winners.second.template host<std::int64_t>()==std::vector<std::int64_t>{1,0},"complex value-index pair");
  auto imag=series({{0,-0.},{0,1},{0,0},{0,2}}).reshape({2,2});
  check(imag.any(1,false).to(D::Int64).template host<std::int64_t>()==std::vector<std::int64_t>{1,1}
        && imag.all(0,false).to(D::Int64).template host<std::int64_t>()==std::vector<std::int64_t>{0,1},
        "imaginary-only truth");
  check(z.amax().template item<C>()==C(-6,0),"complex largest radius");
  check(z.amin().template item<C>()==C(0,-5),"complex phase tie");
  auto row=z.amax(-1,true);
  check(row.size(1)==1 && row.template host<C>()==std::vector<C>{{-6,0},{-3,4}},"complex row max");
  check(z.transpose(0,1).amin(1,false).template host<C>()==
        std::vector<C>{{3,4},{0,5},{0,-5}},"complex column min");
  auto cut=series({{0,-1},{-1,-R(0)},{-1,0}});
  check(std::signbit(cut.amax().template item<C>().imag()),"phase tie preserves first sign");
  auto big=series({{L::max(),L::max()},{L::max(),1}});
  check(big.amax().template item<C>().imag()==L::max(),"overflowing norm");
  auto tiny=series({{L::denorm_min(),L::denorm_min()},{L::denorm_min(),0}});
  check(tiny.amin().template item<C>().imag()==0,"underflowing norm");
  auto bad=series({{1,2},{L::infinity(),0},{L::quiet_NaN(),1}});
  check(std::isnan(bad.amin().template item<C>().real()) &&
        std::isnan(bad.amax().template item<C>().real()),"complex NaN extrema");
  auto r=z.transpose(0,1).relu().template host<C>();
  check(r==std::vector<C>{{3,4},{0,4},{0,0},{0,5},{0,0},{5,0}},"component ReLU");
  auto p=z.softmax(-1), l=z.log_softmax(1);
  check(p.scalar_type()==(sizeof(R)==4?D::Float32:D::Float64) && l.scalar_type()==p.scalar_type(),"complex probability precision");
  auto prob=p.template host<R>(),logs=l.template host<R>();
  for (int j=0;j<6;++j) {
    double ref=j>=3 ? 1./3 : (j==1 ? std::exp(1.) : 1.)/(2+std::exp(1.));
    check(std::abs(prob[j]-ref)<8*L::epsilon() && std::abs(logs[j]-std::log(ref))<8*L::epsilon(),"complex probabilities");
  }
  auto a=series({{-1,2},{3,-4},{0,0}});
  a.tracks_slope_(true);
  auto y=a.relu();
  (y.real()+y.imag()).sum().reverse();
  check(a.sensitivity().template host<C>()==std::vector<C>{{0,1},{1,0},{0,0}},"complex ReLU gradient");
  auto b=series({{3,4},{3,4},{0,5}});
  b.tracks_slope_(true);
  b.amin().real().reverse();
  check(b.sensitivity().template host<C>()==std::vector<C>{{.5,0},{.5,0},{0,0}},"complex extrema gradient");
  for (bool log:{false,true}) {
    auto c=series({{3,4},{0,0}});
    c.tracks_slope_(true);
    auto q=log?c.log_softmax(0):c.softmax(0);
    q.select(0,0).reverse();
    auto g=c.sensitivity().template host<C>();
    const double f=1/(1+std::exp(-5.));
    const R scale=R((log?1:f)*(1-f));
    check(std::abs(g[0]-C(R(.6)*scale,R(.8)*scale))<8*L::epsilon() && g[1]==C(0),"probability gradient");
  }
}

void spans_and_masks() {
  // Cross worker and row boundaries, including a broadcast dimension and
  // a noncontiguous output. Each callback records its own disjoint slot.
  constexpr std::int64_t rows=1025,cols=257;
  std::vector<float> values(rows*cols);
  for (std::int64_t i=0;i<rows*cols;++i) values[i]=float(i);
  auto x=pluss::make_series(values).reshape({cols,rows}).transpose(0,1);
  auto b=pluss::series::ones({1,cols},D::Float32);
  auto mask=pluss::make_series(values).slice(0,0,rows,1).reshape({rows,1}).gt(511.);
  auto target=x.clone().transpose(0,1).contiguous().transpose(0,1);
  std::vector<std::uint8_t> visited(rows*cols,0);
  auto it=SeriesIterator::ternary(mask,x,b,target);
  it.for_each_index_ternary([&](auto at,auto m,auto a,auto rhs,auto dst) {
    const auto i=at/cols,j=at%cols;
    visited[at]=(m==i && a==j*rows+i && rhs==j && dst==j*rows+i);
  });
  check(std::count(visited.begin(),visited.end(),1)==rows*cols,"ternary offsets");
  auto selected=x.masked_select(mask).host<float>();
  check(selected.size()==513*cols,"broadcast select length");
  for (std::int64_t i=512;i<rows;++i)
    for (std::int64_t j=0;j<cols;++j)
      check(selected[(i-512)*cols+j]==values[j*rows+i],"stable select order");
  auto y=x.where(mask,b).host<float>();
  for (std::int64_t i=0;i<rows*cols;++i)
    check(y[i]==(i/cols<512 ? 1.f : values[(i%cols)*rows+i/cols]),"broadcast where");
  auto dense=x.contiguous();
  auto full=dense.masked_select(dense.gt(-1.)).host<float>();
  auto expected=dense.host<float>();
  check(full.size()==expected.size(),"dense mask length");
  for (unsigned j=0;j<full.size();++j) if (full[j]!=expected[j]) {
    std::cerr<<"bad index "<<j<<" got "<<full[j]<<" expected "<<expected[j]<<std::endl;
    throw std::runtime_error("full dense mask");
  }
  check(dense.masked_select(dense.gt(double(rows*cols))).numel()==0,"empty mask");
  auto small=pluss::make_series(std::vector<float>{1,1,1,1,1,1}).reshape({2,3});
  auto flags=pluss::make_series(std::vector<float>{1,0,1}).gt(0.);
  for (auto d:{D::Bool,D::UInt8,D::UInt16,D::UInt32,D::UInt64,D::Int8,D::Int16,D::Int32,D::Int64,
               D::Float8E4M3FN,D::Float8E5M2,D::Float16,D::BFloat16,D::Float32,D::Float64,D::Complex64,D::Complex128}) {
    auto v=small.to(d);
    check(pluss::series::ones({6},d).to(D::Float32).host<float>()==std::vector<float>(6,1),"typed ones");
    auto bits=pluss::make_series(std::vector<float>{1,0,1,0,0,1}).to(d).reshape({2,3});
    check(bits.all(0,false).to(D::Int64).host<std::int64_t>()==std::vector<std::int64_t>{0,0,1},"typed all");
    check(bits.any(0,false).to(D::Int64).host<std::int64_t>()==std::vector<std::int64_t>{1,0,1},"typed any");
    check(bits.argmax(0,false).host<std::int64_t>()==std::vector<std::int64_t>{0,0,0},"typed argmax ties");
    check(bits.argmin(0,false).host<std::int64_t>()==std::vector<std::int64_t>{1,0,0},"typed argmin ties");
    check(v.masked_select(flags).to(D::Float32).host<float>()==std::vector<float>(4,1),"typed mask");
    check(v.cumsum(1,false).to(D::Float32).host<float>()==std::vector<float>{1,2,3,1,2,3},"typed cumsum");
    check(v.cumprod(0,false).to(D::Float32).host<float>()==std::vector<float>(6,1),"typed cumprod");
  }
  auto seq=pluss::series::ones({3,129},D::Float16).cumsum(0,false).to(D::Float32).host<float>();
  for (int i=0;i<387;++i) check(seq[i]==1+i/129,"scan tail");
  auto hi=std::numeric_limits<std::int64_t>::max();
  auto overflow=pluss::make_series(std::vector<std::int64_t>{hi,2});
  check(overflow.cumprod(0,false).host<std::int64_t>()[1]==-2,"integer product wrap");
}

void dense_extrema() {
  for (auto d:{D::UInt8,D::UInt16,D::UInt32,D::UInt64,D::Int8,D::Int16,D::Int32,D::Int64,
               D::Float8E4M3FN,D::Float8E5M2,D::Float16,D::BFloat16}) {
    std::vector<float> v(262147,2);
    v[131074]=4;
    v.back()=1;
    auto a=pluss::make_series(v).to(d);
    check(a.amax().to(D::Float32).item<float>()==4 && a.amin().to(D::Float32).item<float>()==1,"dense extrema");
  }
}

} // namespace

int main() {
  spans_and_masks();
  for (auto d:{D::UInt8,D::UInt16,D::UInt32,D::UInt64}) {
    auto u=pluss::make_series(std::vector<double>{2,3,4}).to(d);
    check(u.abs().square().to(D::Float64).host<double>()==std::vector<double>{4,9,16},"unsigned square");
    check(u.prod().to(D::Float64).item<double>()==24,"unsigned product");
  }
  complex_order_and_activation<float>();
  complex_order_and_activation<double>();
  dense_extrema();
  dense_complex_math<float>();
  dense_complex_math<double>();
  narrow_accuracy(D::Float16,float16_to_float,float16_from_float);
  narrow_accuracy(D::BFloat16,bfloat16_to_float,bfloat16_from_float);
  arithmetic_accuracy();
  auto x=pluss::make_series(std::vector<double>{1,2,1,2}).reshape({2,2});
  for (auto d:{D::UInt8,D::UInt16,D::UInt32,D::UInt64,D::Int8,D::Int16,D::Int32,D::Int64}) {
    auto a=x.to(d);
    check(a.sum().to(D::Float64).item<double>()==6,"integer sum");
    check(std::abs(a.softmax(1).host<float>()[0]-.26894142137)<1e-6,"softmax");
    check(std::abs(a.logsumexp(1).host<float>()[0]-2.3132616875)<1e-6,"logsumexp");
  }
  for (auto d:{D::Bool,D::UInt8,D::UInt16,D::UInt32,D::UInt64,D::Int8,D::Int16,D::Int32,D::Int64,
               D::Float8E4M3FN,D::Float8E5M2,D::Float16,D::BFloat16,D::Float32,D::Float64,D::Complex64,D::Complex128}) {
    auto a=pluss::series::ones({257},D::Float32).to(d);
    const auto add=a.add(a).to(D::Float64).host<double>();
    check(add==std::vector<double>(257,2.),"typed addition");
    const auto mul=a.mul(a).to(D::Float64).host<double>();
    check(mul==std::vector<double>(257,1.),"typed multiplication");
    const auto expected=d==D::BFloat16 ? 256. : 257.;
    check(a.sum().to(D::Float64).item<double>()==expected,"typed sum");
    if (d!=D::Complex64 && d!=D::Complex128)
      check(a.relu().to(D::Float64).host<double>()==std::vector<double>(257,1.),"typed ReLU");
  }
  for (auto d:{D::Float8E4M3FN,D::Float8E5M2}) {
    auto bytes=pluss::series::ones({256},d);
    for (int i=0;i<256;++i) bytes.raw_data()[i]=std::byte(i);
    auto lhs=bytes.reshape({256,1}),rhs=bytes.reshape({1,256});
    auto x32=lhs.to(D::Float32),y32=rhs.to(D::Float32);
    auto equal=[](auto a,auto b) {
      return a.to(D::Int32).template host<std::int32_t>()==b.to(D::Int32).template host<std::int32_t>();
    };
    check(equal(lhs.eq(rhs),x32.eq(y32)) && equal(lhs.ne(rhs),x32.ne(y32)) &&
          equal(lhs.lt(rhs),x32.lt(y32)) && equal(lhs.le(rhs),x32.le(y32)) &&
          equal(lhs.gt(rhs),x32.gt(y32)) && equal(lhs.ge(rhs),x32.ge(y32)),"all FP8 comparison pairs");
    std::vector<double> values(512);
    for (int i=0;i<512;++i) values[i]=(i%33-16)/8.;
    auto a=pluss::make_series(values).to(d);
    const auto actual=a.sin().to(D::Float32).host<float>();
    const auto expected=a.to(D::Float32).sin().to(d).to(D::Float32).host<float>();
    check(actual==expected,"FP8 lookup");
    auto f=a.to(D::Float32);
    check(a.atan().to(D::Float32).host<float>()==f.atan().to(d).to(D::Float32).host<float>(),"FP8 atan table");
    check(a.lt(a.neg()).sum().item<std::int64_t>()==f.lt(f.neg()).sum().item<std::int64_t>(),"FP8 comparisons");
    check(a.var(false).item<float>()==f.var(false).item<float>(),"FP8 accumulation");
    check(a.gelu().host<float>()==f.gelu().host<float>(),"FP8 promoted GELU");
  }
  auto mask=x.gt(1.);
  check(mask.sum().item<std::int64_t>()==2 && mask.mean().item<float>()==.5f,"bool reductions");
  adjacent<std::int64_t>();
  adjacent<std::uint64_t>();
  complex_math<float>();
  complex_math<double>();
  for (auto d:{D::Float16,D::BFloat16}) {
    auto a=pluss::series::ones({2,65536},d);
    check(a.mean().to(D::Float32).item<float>()==1,"narrow mean");
    check(a.mean(1,false).to(D::Float32).host<float>()==std::vector<float>({1,1}),"narrow axis mean");
  }
  std::cout<<"dtype accuracy passed\n";
}
