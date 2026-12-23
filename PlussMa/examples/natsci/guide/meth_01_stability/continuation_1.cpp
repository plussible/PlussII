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
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // the Brusselator u' = 1 - (B + 1) u + u^2 v,  v' = B u - u^2 v, continued in B from the steady state (1, B)
  const continuation::Residual g = [](const Series &u, const Series &b) {
    const auto x = u.select(-1, 0), y = u.select(-1, 1);
    return stack2(x.mul(b.add(1.0)).neg().add(1.0).add(x.square().mul(y)), x.mul(b).sub(x.square().mul(y)));
  };
  continuation::Options opt;
  opt.p_min = 0.5;
  opt.p_max = 4.0;
  const auto branch = continuation::continue_branch(g, vec({1.0, 0.5}), 0.5, opt);
  out.writeln("points on the branch: ", branch.points, ", stopped: ", branch.stopped);
  out.writeln("B at the first and last point: ", flat(branch.p.select(0, 0)), " ", flat(branch.p.select(0, branch.points - 1)));
  out.writeln("unstable eigenvalues there:    ", flat(branch.unstable.select(0, 0)), " ", flat(branch.unstable.select(0, branch.points - 1)));
  for (const auto &s : branch.special)
    out.writeln(continuation::to_string(s.kind), " at B = ", s.p, ", u = ", s.u, ", frequency omega = ", s.omega);
}
