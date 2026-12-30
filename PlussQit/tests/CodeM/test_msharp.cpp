#include <pluss/pluss.h>
#include <pluss/tils/kit/parallel.h>
#include <array>
#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>

namespace ms = pluss::msharp;
namespace pt = pluss::tils;
using namespace std::chrono_literals;
void check(bool ok) {
  if (!ok) throw std::runtime_error("MSharp invariant failed");
}

int main() {
  check(ms::CpuBudget{128,8,4,2}.workers()==2);
  check(ms::CpuBudget{128,4,0,32}.workers()==4);
  check(ms::detail::quota_limit(150000,100000)==1);
  check(ms::detail::quota_limit(-1,100000)==0);
  check(ms::detail::positive_limit("2x")==0);
  check(ms::detail::positive_limit("-1")==0);
  auto b=ms::cpu_budget();
  std::cout<<"hardware="<<b.hardware<<" affinity="<<b.affinity<<" quota="<<b.quota
           <<" requested="<<b.requested<<" budget="<<b.workers()<<std::endl;
  check(pt::threads()==b.workers());
  std::atomic<int> active{0}, peak{0};
  auto exercise=[&]{
    for(int k=0;k<100;++k) {
      std::array<std::atomic<int>,257> visits{};
      ms::parallel_for(0,257,7,[&](auto first,auto last) {
        check(ms::parallel_worker_flag());
        auto self=std::this_thread::get_id();
        ms::parallel_for(first,last,1,[&](auto i,auto end) {
          check(std::this_thread::get_id()==self);
          for(;i<end;++i) ++visits[i];
        });
      });
      for(auto& n:visits) check(n==1);
    }
  };
  ms::parallel_for(0,128,1,[&](auto,auto) {
    auto n=++active;
    auto old=peak.load();
    while(old<n && !peak.compare_exchange_weak(old,n)) {}
    std::this_thread::sleep_for(100us);
    --active;
  });
  check(peak<=int(b.workers()));
  auto a=std::async(std::launch::async,exercise);
  auto c=std::async(std::launch::async,exercise);
  exercise(); a.get(); c.get();
  auto f=pt::spawn(exercise),g=pt::spawn(exercise);
  pt::wait(f,g); f.get();g.get();
  // Reserve all but one slot with independent tasks. The last caller
  // must not start another team, even if its callback takes a while.
  if (b.workers()>1 && b.workers()<=16) {
    std::promise<void> release;
    auto gate=release.get_future().share();
    std::atomic<unsigned> ready{0};
    std::vector<pt::Future<void>> blocked;
    for(unsigned i=1;i<b.workers();++i)
      blocked.push_back(pt::spawn([&]{ ++ready; gate.wait(); }));
    auto deadline=std::chrono::steady_clock::now()+5s;
    while(ready!=b.workers()-1 && std::chrono::steady_clock::now()<deadline) std::this_thread::yield();
    auto caller=std::this_thread::get_id();
    std::atomic<bool> extra{false};
    ms::parallel_for(0,64,1,[&](auto,auto){
      if (std::this_thread::get_id()!=caller) extra=true;
      std::this_thread::sleep_for(100us);
    });
    release.set_value();
    pt::wait(blocked);
    check(ready==b.workers()-1 && !extra);
  }
  auto x=pluss::series::ones({1048577},pluss::ScalarType::Float32);
  pt::parfor(0,8,[&](std::int64_t){
    check(ms::parallel_worker_flag());
    check(x.add(x).sum().item<float>()==2097154);
  });
  // A callback can synchronously wait on a different caller of the same pool.
  std::atomic<bool> once{false};
  ms::parallel_for(0,64,1,[&](auto,auto) {
    if (once.exchange(true)) return;
    auto other=std::async(std::launch::async,exercise);
    if(other.wait_for(5s)!=std::future_status::ready) std::abort();
    other.get();
  });
  bool caught=false;
  try {
    ms::parallel_for(0,128,1,[](auto,auto){throw std::logic_error("worker");});
  } catch(const std::logic_error& e) { caught=std::string(e.what())=="worker"; }
  check(caught && !ms::parallel_worker_flag());
  bool stopped=false;
  try {
    ms::parallel_for(0,256,1,[](auto,auto){ms::stop_requested_flag()=true;});
  } catch(const pluss::Error&) { stopped=true; }
  check(stopped && !ms::stop_requested_flag());
  exercise();
  check(ms::loops_active()==0 && !ms::parallel_worker_flag());
  std::cout<<"peak="<<peak<<" MSharp tests passed\n";
}
