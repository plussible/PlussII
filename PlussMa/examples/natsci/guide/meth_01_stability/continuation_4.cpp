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
  const continuation::Residual g = [](const Series &u, const Series &a) {
    const auto x = u.select(-1, 0), y = u.select(-1, 1);
    return stack2(a.div(y.square().add(1.0)).sub(x), a.div(x.square().add(1.0)).sub(y));
  };
  continuation::Options opt;
  opt.p_min = 0.1;
  opt.p_max = 6.0;
  const auto symmetric = continuation::continue_branch(g, vec({0.1, 0.1}), 0.1, opt);
  const auto &bp = symmetric.special.front();
  const auto dirs = continuation::branch_directions(g, vec(bp.u), bp.p, {0.7, 0.7, 0.1});
  // the second direction is the symmetric line itself; the one that changes x - y leaves it. A branch and its mirror image (x and y swapped)
  // are the two signs of that direction: start a little way along +d and along -d, with the matching tangent
  for (const auto &d : dirs) {
    if (std::abs(d[0] - d[1]) < 1e-3)
      continue;
    for (const double sign : {1.0, -1.0}) {
      const std::vector<double> t{sign * d[0], sign * d[1], sign * d[2]};
      const auto branch = continuation::continue_branch(g, vec({bp.u[0] + 1e-4 * t[0], bp.u[1] + 1e-4 * t[1]}), bp.p + 1e-4 * t[2], opt, 1.0, t);
      const auto last = branch.points - 1;
      out.writeln("start direction (dx, dy) = ", std::vector<double>{t[0], t[1]}, ": ", branch.points, " points, stopped: ", branch.stopped);
      out.writeln("  at the end a = ", flat(branch.p.select(0, last)), ", (x, y) = ", flat(branch.u.select(0, last)), ", unstable = ", flat(branch.unstable.select(0, last)));
    }
  }
}
