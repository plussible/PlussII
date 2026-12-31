// Compare public calls with identical inputs, allocation and output lifetime.
#include <pluss/pluss.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using Clock=std::chrono::steady_clock;
template<class F>
double sample(F fn,int calls) {
  const auto start=Clock::now();
  for (int i=0;i<calls;++i) {
    const auto value=fn();
    if (!value.defined()) throw std::runtime_error("missing result");
  }
  return std::chrono::duration<double,std::micro>(Clock::now()-start).count()/calls;
}

template<class T>
void run(int n) {
  std::vector<T> data(n);
  for (int i=0;i<n;++i) data[i]=T((i*73)%8192-4096)/T(2048);
  const auto x=pluss::make_series(data);
  const auto eager=[&]{return (x*2.+1.).exp();};
  const auto fused=[&]{return x.affine_exp(2.,1.);};
  const auto hyper=[&]{return x.tanh();};
  const auto a=eager().template host<T>(),b=fused().template host<T>();
  for (int i=0;i<n;++i) {
    const auto ref=std::exp(double(data[i])*2.+1.);
    if (!(std::abs(a[i]-ref)<=ref*4*std::numeric_limits<T>::epsilon() &&
          std::abs(b[i]-ref)<=ref*4*std::numeric_limits<T>::epsilon()))
      throw std::runtime_error("affine accuracy");
  }
  hyper();
  const int calls=std::max(1,262144/n);
  std::array<double,15> plain,combined,tanh;
  for (unsigned j=0;j<plain.size();++j) {
    if (j%2) combined[j]=sample(fused,calls);
    plain[j]=sample(eager,calls);
    if (!(j%2)) combined[j]=sample(fused,calls);
    tanh[j]=sample(hyper,calls);
  }
  auto median=[](auto v){std::sort(v.begin(),v.end());return v[v.size()/2];};
  std::cout<<8*sizeof(T)<<','<<n<<','<<median(plain)<<','<<median(combined)<<','<<median(tanh)<<'\n';
}
}
int main() {
  std::cout<<"bits,n,eager_us,fused_us,tanh_us\n";
  for (int n:{1024,65537,1048576,4194304}) {run<float>(n);run<double>(n);}
}
