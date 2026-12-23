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

static Series brusselator(const Series &u, const Series &b, double sign) {
  const auto x = u.select(-1, 0), y = u.select(-1, 1);
  return stack2(x.mul(b.add(1.0)).neg().add(1.0).add(x.square().mul(y)).mul(sign), x.mul(b).sub(x.square().mul(y)).mul(sign));
}
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // the unstable count and the Hopf test read the residual as the vector field of u' = G(u, p). Written as "consumption minus production" the sign is
  // reversed: the equilibria are the same but every eigenvalue changes sign, so the labels flip
  continuation::Options opt;
  opt.p_min = 0.5;
  opt.p_max = 4.0;
  for (const double sign : {1.0, -1.0}) {
    const auto b = continuation::continue_branch([sign](const Series &u, const Series &p) { return brusselator(u, p, sign); }, vec({1.0, 0.5}), 0.5, opt);
    out.writeln(sign > 0 ? "production - consumption:" : "consumption - production:", "  unstable at B = 0.5: ", flat(b.unstable.select(0, 0)), ", at the end: ", flat(b.unstable.select(0, b.points - 1)), ", Hopf points found: ", b.special.size());
  }
}
