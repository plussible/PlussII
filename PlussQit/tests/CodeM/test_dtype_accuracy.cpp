#include <pluss/pluss.h>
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

int main() {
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
    std::vector<double> values(512);
    for (int i=0;i<512;++i) values[i]=(i%33-16)/8.;
    auto a=pluss::make_series(values).to(d);
    const auto actual=a.sin().to(D::Float32).host<float>();
    const auto expected=a.to(D::Float32).sin().to(d).to(D::Float32).host<float>();
    check(actual==expected,"FP8 lookup");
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
