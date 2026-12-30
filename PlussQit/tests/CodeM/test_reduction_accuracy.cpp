#include <pluss/pluss.h>
#include "MSharp/Parallel.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

void check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

template<class T>
void test() {
  using L=std::numeric_limits<T>;
  const T big=std::ldexp(T(1),L::digits+4);
  auto series=[](std::initializer_list<T> list){return pluss::make_series(std::vector<T>(list));};
  auto cancel=series({big,1,-big});
  check(cancel.sum().template item<T>()==1,"cancellation");
  auto hi=series({L::max(),L::max()});
  check(hi.mean().template item<T>()==L::max(),"mean overflow");
  check(hi.mean(0,false).template item<T>()==L::max(),"axis mean overflow");
  check(hi.var(false).template item<T>()==0,"constant variance");
  auto wide=series({-L::max(),L::max()});
  check(wide.std(false).template item<T>()==L::max(),"scaled deviation");
  auto tiny=series({-L::min(),L::min()});
  check(tiny.std(false).template item<T>()==L::min(),"tiny deviation");
  check(std::isnan(series({1}).var(true).template item<T>()),"sample singleton");
  check(series({1}).var(false).template item<T>()==0,"population singleton");
  auto nf=series({1,L::quiet_NaN(),2});
  check(std::isnan(nf.amax().template item<T>()) && std::isnan(nf.amin().template item<T>()),"NaN extrema");
  check(std::isnan(series({L::infinity(),-L::infinity()}).sum().template item<T>()),"mixed infinities");
  check(std::isnan(series({L::infinity(),1}).std(false).template item<T>()),"nonfinite deviation");
  auto z=series({-T(0),T(0)});
  check(std::signbit(z.amin().template item<T>()) && !std::signbit(z.sum().template item<T>()),"signed zeros");
  std::vector<T> ties(131075,T(1));
  ties[31]=-T(0);
  ties[32]=T(0);
  check(std::signbit(pluss::make_series(ties).amin().template item<T>()),"lane order for tied zeros");
  ties[63]=L::quiet_NaN();
  check(std::isnan(pluss::make_series(ties).amax().template item<T>()),"lane NaN retained");
  auto m=series({1,2,3,4,5,6}).reshape({2,3});
  auto t=m.transpose(0,1);
  check(t.sum(-1,false).template host<T>()==std::vector<T>({5,7,9}),"transpose sum");
  check(t.mean(0,true).template host<T>()==std::vector<T>({2,5}),"transpose mean");
  check(t.amax(1,false).template host<T>()==std::vector<T>({4,5,6}),"transpose maximum");
  check(t.amin(0,false).template host<T>()==std::vector<T>({1,4}),"transpose minimum");
  check(m.var(-1,true,true).template host<T>()==std::vector<T>({1,1}),"axis variance");
  auto empty=pluss::series::ones({2,0},m.scalar_type());
  check(empty.sum(1,false).template host<T>()==std::vector<T>({0,0}),"empty sum");
  for(auto v:empty.mean(1,false).template host<T>()) check(std::isnan(v),"empty mean");
  auto base=std::ldexp(T(1),L::digits-2);
  auto offset=series({base,base+1,base+2,base+3});
  check(offset.var(false).template item<T>()==T(1.25),"variance at offset");
  m.tracks_slope_(true);
  m.transpose(0,1).mean(1,false).sum().reverse();
  check(m.sensitivity().template host<T>()==std::vector<T>(6,T(.5)),"transpose gradient");
  auto u=series({1,2,3});
  u.tracks_slope_(true);
  u.var(true).reverse();
  check(u.sensitivity().template host<T>()==std::vector<T>({-1,0,1}),"variance gradient");
  std::vector<T> a(1048579);
  for(std::size_t i=0;i<a.size();++i) a[i]=T(int(i%101)-50)/T(37);
  auto x=pluss::make_series(a);
  auto v=x.var(true).template item<T>();
  auto sum=x.sum().template item<T>();
  pluss::msharp::WorkerScope serial;
  check(x.sum().template item<T>()==sum && x.var(true).template item<T>()==v,"thread reproducibility");
}
int main() {
  test<float>();
  test<double>();
  std::cout<<"reduction accuracy tests passed\n";
}
