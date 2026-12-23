#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace population = biology::population;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace ipm = population::ipm;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto m = ipm::mesh(0.0, 10.0, 100);
  const ipm::Kernel survival_growth = [](const pluss::Series &zp, const pluss::Series &z) {
    return z.sub(3.0).mul(-1.0).exp().add(1.0).reciprocal().mul(ipm::gaussian_density(zp, z.mul(0.9).add(0.7), z.mul(0.0).add(0.8)));
  };
  const ipm::Kernel fecundity = [](const pluss::Series &zp, const pluss::Series &z) {
    return z.mul(0.15).mul(ipm::gaussian_density(zp, z.mul(0.0).add(1.0), z.mul(0.0).add(0.5)));
  };
  const auto p = ipm::discretize(survival_growth, m), f = ipm::discretize(fecundity, m);
  // how long a plant of each size is expected to live (in years), and the net reproductive rate
  const auto life = flat(ipm::life_expectancy(p));
  out.writeln("life expectancy of a plant of size 0.5, 2.5, 5, 7.5, 9.5 = ", std::vector<double>{life[5], life[25], life[50], life[75], life[95]});
  out.writeln("net reproductive rate R0 = ", flat(ipm::net_reproductive_rate(p, f)));
  // lambda of the full model and the elasticity of lambda to survival-growth versus fecundity
  const auto a = p.add(f);
  const auto result = ipm::analyze(a, m.h);
  const auto el = result.elasticity;
  out.writeln("lambda = ", flat(result.lambda));
  out.writeln("total elasticity (should be 1) = ", flat(el.sum().mul(m.h * m.h)));
}
