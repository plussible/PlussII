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
  // a toggle switch: two genes repress each other.  x' = a / (1 + y^2) - x,  y' = a / (1 + x^2) - y, continued in the expression rate a
  const continuation::Residual g = [](const Series &u, const Series &a) {
    const auto x = u.select(-1, 0), y = u.select(-1, 1);
    return stack2(a.div(y.square().add(1.0)).sub(x), a.div(x.square().add(1.0)).sub(y));
  };
  continuation::Options opt;
  opt.p_min = 0.1;
  opt.p_max = 6.0;
  const auto symmetric = continuation::continue_branch(g, vec({0.1, 0.1}), 0.1, opt);
  const auto &bp = symmetric.special.front();
  out.writeln("symmetric branch: unstable modes at a = 0.1: ", flat(symmetric.unstable.select(0, 0)), ", at the end (a = ", flat(symmetric.p.select(0, symmetric.points - 1)), "): ", flat(symmetric.unstable.select(0, symmetric.points - 1)));
  out.writeln(continuation::to_string(bp.kind), " at a = ", bp.p, ", u = ", bp.u);
  // at a branch point the tangent of the branch we came along is known: here (x, y, a) moves along the symmetric line
  const auto dirs = continuation::branch_directions(g, vec(bp.u), bp.p, {0.7, 0.7, 0.1});
  out.writeln("directions found: ", dirs.size());
  for (const auto &d : dirs)
    out.writeln("  direction (dx, dy, da) = ", d);
}
