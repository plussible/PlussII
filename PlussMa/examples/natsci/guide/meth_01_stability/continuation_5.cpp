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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const continuation::Residual g = [](const Series &u, const Series &k) {
    return u.mul(0.56).mul(u.div(k.unsqueeze(-1)).neg().add(1.0)).sub(u.square().div(u.square().add(1.0)));
  };
  // a point budget that is too small ends the run before the branch has shown its folds: read branch.stopped
  continuation::Options small;
  small.p_min = 1.0;
  small.p_max = 20.0;
  small.max_points = 60;
  const auto cut = continuation::continue_branch(g, vec({0.8}), 2.0, small);
  out.writeln("max_points = 60:   ", cut.points, " points, stopped: ", cut.stopped, ", special points found: ", cut.special.size());
  small.max_points = 2000;
  const auto full = continuation::continue_branch(g, vec({0.8}), 2.0, small);
  out.writeln("max_points = 2000: ", full.points, " points, stopped: ", full.stopped, ", special points found: ", full.special.size());
}
