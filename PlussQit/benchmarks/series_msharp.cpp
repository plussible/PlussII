#include <pluss/pluss.h>
#include <pluss/tils/kit/parallel.h>
#include "CodeM/native/cpu/CpuDispatch.h"
#include <chrono>
#include <iostream>
#include <array>
#include <future>
using namespace pluss;
namespace ms = pluss::msharp;
namespace d = pluss::codem::native::cpu::dispatch;
using Clock = std::chrono::steady_clock;

template<class F> double median(F work) {
  std::array<double,31> samples{};
  work();
  for (auto& us : samples) {
    auto start = Clock::now();
    work();
    us = std::chrono::duration<double,std::micro>(Clock::now()-start).count();
  }
  std::sort(samples.begin(),samples.end());
  return samples[15];
}

template<class T> void measure(d::SpanOps<T> ops) {
  for (int n : {65536,262144,524288,1048576,4194304}) {
    std::vector<T> a(n,1), b(n,2), c(n);
    for(int grain : {32768,65536,131072,262144,n}) {
      auto us = median([&] {
        ms::parallel_for(0,n,grain,[&](auto i, auto end) {
          ops.add(a.data()+i,b.data()+i,c.data()+i,end-i);
        });
      });
      if (!std::all_of(c.begin(),c.end(),[](T x){return x==3;})) throw std::runtime_error("span");
      std::cout<<"span,"<<sizeof(T)*8<<','<<n<<','<<grain<<','<<us<<'\n';
    }
    auto x = make_series(a), y = make_series(b);
    auto us = median([&]{ auto z = x.add(y); });
    std::cout<<"series,"<<sizeof(T)*8<<','<<n<<",0,"<<us<<'\n';
    if(n==1048576) {
      auto batch=[&]{ for(int i=0;i<8;++i) { auto z=x.add(y); } };
      auto concurrent=median([&]{
        auto f=std::async(std::launch::async,batch);
        batch(); f.get();
      });
      auto tasks=median([&]{
        auto f=tils::spawn(batch), g=tils::spawn(batch);
        tils::wait(f,g); f.get(); g.get();
      });
      std::cout<<"concurrent,"<<sizeof(T)*8<<','<<n<<",0,"<<concurrent<<"\nspawn,"<<sizeof(T)*8<<','<<n<<",0,"<<tasks<<'\n';
    }
  }
}

int main(){
  auto& table=d::arithmetic();
  std::cout<<"route="<<d::name(table.selected.route)<<" pool="<<tils::threads()<<"\ncase,bits,n,grain,median_us\n";
  measure(table.f32);
  measure(table.f64);
}
