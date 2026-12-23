#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace continuation = common::continuation;
using pluss::Series;
static Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const Series &s) { return s.reshape({s.numel()}).items<double>(); }

// the residual G(u, p) of an equilibrium problem is called with u [K, n] and p [K]: K independent lanes, the last axis the species
static Series stack2(const Series &a, const Series &b) { return a.unsqueeze(-1).unite(std::vector<Series>{b.unsqueeze(-1)}, -1); }

int main() {
  OutputEngine out;
  const continuation::Residual g = [](const Series &u, const Series &k) {
    return u.mul(0.56).mul(u.div(k.unsqueeze(-1)).neg().add(1.0)).sub(u.square().div(u.square().add(1.0)));
  };
  continuation::Options opt;
  try {
    (void)continuation::continue_branch(g, vec({std::nan("")}), 2.0, opt);
  } catch (const pluss::Error &e) {
    out.writeln("NaN start:        ", e.message());
  }
  try {
    (void)continuation::continue_branch(g, pluss::series::make(0.8).to(pluss::ScalarType::Float64), 2.0, opt);
  } catch (const pluss::Error &e) {
    out.writeln("scalar start:     ", e.message());
  }
  opt.p_min = 5.0;
  opt.p_max = 20.0;
  try {
    const auto b = continuation::continue_branch(g, vec({0.8}), 2.0, opt);
    out.writeln("start outside the window: ", b.points, " points, stopped: ", b.stopped);
  } catch (const pluss::Error &e) {
    out.writeln("start outside the window: ", e.message());
  }
}
