// Measure the public operation, including automatic promotion and allocation.
// Record rejected combinations separately. A rejected operation is not a timing.
#include <pluss/pluss.h>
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
int main() {
  constexpr int rows=256,cols=257;
  std::vector<double> real(rows*cols);
  std::vector<Z> complex(rows*cols);
  for (int i=0;i<rows*cols;++i) {
    real[i]=1+i%2;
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
    for (auto [name,op]:operations) {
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
