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
  // spruce-budworm outbreak:  u' = 0.56 u (1 - u / K) - u^2 / (1 + u^2),  continued in the carrying capacity K
  const continuation::Residual g = [](const Series &u, const Series &k) {
    return u.mul(0.56).mul(u.div(k.unsqueeze(-1)).neg().add(1.0)).sub(u.square().div(u.square().add(1.0)));
  };
  continuation::Options opt;
  opt.p_min = 1.0;
  opt.p_max = 20.0;
  const auto branch = continuation::continue_branch(g, vec({0.8}), 2.0, opt);
  out.writeln("points: ", branch.points, ", stopped: ", branch.stopped);
  for (const auto &s : branch.special)
    out.writeln(continuation::to_string(s.kind), " at K = ", s.p, ", u = ", s.u);
  // the folds bracket a window of bistability; the unstable count labels each piece of the branch
  const auto p = flat(branch.p), n = flat(branch.unstable);
  for (const std::int64_t i : {std::int64_t{0}, branch.points / 4, branch.points / 2, 3 * branch.points / 4, branch.points - 1})
    out.writeln("K = ", p[static_cast<std::size_t>(i)], "  u = ", flat(branch.u.select(0, i)), "  unstable = ", n[static_cast<std::size_t>(i)]);
}
