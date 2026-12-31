#include <pluss/pluss.h>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

static void check(bool passed,const char* what) {
  if (!passed) throw std::runtime_error(what);
}

template<class T>
void run() {
  using L=std::numeric_limits<T>;
  auto series=[](std::initializer_list<T> values) { return pluss::make_series(std::vector<T>(values)); };
  const auto none=pluss::series::undefined();
  const T tail=sizeof(T)==4 ? -90 : -710;
  auto z=series({tail,0,L::infinity(),-L::infinity(),L::quiet_NaN(),-1});
  const auto s=z.sigmoid().template host<T>();
  check(s[0]>0 && std::abs(s[0]/std::exp(double(tail))-1)<1e-5,"sigmoid negative tail");
  check(s[1]==T(.5) && s[2]==1 && s[3]==0 && std::isnan(s[4]),"sigmoid limits");
  std::vector<T> grid(65539);
  for (int i=0;i<int(grid.size());++i) grid[i]=T(i-32768)/T(256);
  grid[7]=tail;
  grid[671]=L::quiet_NaN();
  grid[815]=L::infinity();
  grid[1423]=-L::infinity();
  grid[24]=-T(0);
  const auto relu=pluss::make_series(grid).relu().template host<T>();
  for (unsigned i=0;i<grid.size();++i)
    check(std::isnan(grid[i]) ? std::isnan(relu[i]) :
          relu[i]==std::max(T(0),grid[i]) && !std::signbit(relu[i]),"ReLU vector lane");
  const auto actual=pluss::make_series(grid).sigmoid().template host<T>();
  for (unsigned i=0;i<grid.size();++i) {
    const long double u=std::exp(-std::abs((long double)grid[i]));
    const T expected=T((grid[i]<0 ? u : 1)/(1+u));
    check((std::isnan(expected) && std::isnan(actual[i])) ||
          std::abs(actual[i]-expected)<=4*L::epsilon()*expected+L::denorm_min(),"dense sigmoid");
  }
  auto t=z.reshape({2,3}).transpose(0,1);
  auto a=t.sigmoid().template host<T>();
  check(a[0]>0 && a[1]==0 && a[2]==.5 && std::isnan(a[3]),"strided sigmoid");
  check(std::isnan(t.relu().template host<T>()[3]),"strided relu NaN");
  auto g=series({-2,0,2});
  g.tracks_slope_(true);
  g.sigmoid().sum().reverse();
  auto grad=g.sensitivity().template host<T>();
  check(grad[1]==.25 && std::abs(grad[0]-grad[2])<8*L::epsilon(),"sigmoid reverse");
  auto u=series({-8,0,8}).gelu(false).template host<T>();
  check(u[0]<0 && std::abs(u[0]/(-4*std::erfc(8/std::sqrt(2.)))-1)<1e-5,"exact GELU tail");
  for (bool approx:{true,false}) {
    auto q=series({-2,0,2});
    q.tracks_slope_(true);
    q.gelu(approx).sum().reverse();
    const auto dq=q.sensitivity().template host<T>();
    const double h=1e-5;
    auto f=[&](double v) {
      return .5*v*(approx ? 1+std::tanh(.7978845608028654*(v+.044715*v*v*v))
                          : std::erfc(-v/std::sqrt(2.)));
    };
    for (int i=0;i<3;++i) {
      double v=2*i-2;
      check(std::abs(dq[i]-(f(v+h)-f(v-h))/(2*h))<1e-9+8*L::epsilon(),"GELU gradient");
    }
  }
  const T base=std::ldexp(T(1),L::digits-1);
  auto x=series({base,base+1,base+2,base+3}).reshape({1,4});
  x.tracks_slope_(true);
  auto y=x.layer_norm({4},none,none,0.);
  auto v=y.template host<T>();
  for (int i=0;i<4;++i) check(std::abs(v[i]-(i-1.5)/std::sqrt(1.25))<8*L::epsilon(),"layer offset");
  y.sum().reverse();
  for (auto d:x.sensitivity().template host<T>()) check(std::abs(d)<8*L::epsilon(),"layer reverse");
  auto wide=series({-L::max(),L::max()}).layer_norm({2},none,none,0.).template host<T>();
  check(wide[0]==-1 && wide[1]==1,"wide layer");
  for (int width:{2,7,511,512,513,1027}) {
    std::vector<T> row(width,T(base));
    auto r=pluss::make_series(row).reshape({1,width});
    auto prob=r.softmax(1).template host<T>();
    auto logs=r.log_softmax(1).template host<T>();
    for (int j=0;j<width;++j) {
      check(std::abs(prob[j]*width-1)<8*L::epsilon(),"softmax offset");
      check(std::abs(logs[j]+std::log(width))<16*L::epsilon(),"log softmax offset");
    }
  }
}
int main() {run<float>();run<double>();std::cout<<"activation accuracy passed\n";}
