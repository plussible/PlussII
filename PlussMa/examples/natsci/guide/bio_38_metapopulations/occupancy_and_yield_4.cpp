#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace dynamics = natsci::common::dynamics;
namespace ecology = biology::population::ecology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a fixed quota h instead of a fixed effort: dN/dt = r N (1 - N/K) - h. Two equilibria exist only while h <= r K / 4 = 12.5
  const double r = 0.5, K = 100.0;
  for (double h : {5.0, 10.0, 12.5, 15.0}) {
    const auto eq = ecology::constant_yield_equilibria(r, K, h, vec({0.0}));
    out.writeln("quota ", h, ": exists ", flat(eq.exists)[0], ", stable stock ", flat(eq.stable)[0], ", unstable stock ", flat(eq.unstable)[0]);
  }
  // a population started below the unstable equilibrium (27.6393) collapses even though the quota is below the maximum
  const auto rate = [&](const pluss::Series &n) { return ecology::constant_yield_rate(n, r, K, 10.0); };
  for (double n0 : {30.0, 27.0}) {
    out.writeln("quota 10, start ", n0, ": stock at times 5, 10, 14 = ", flat(dynamics::simulate(rate, vec({n0}), 0.0, 5.0, 500))[0], ", ",
                flat(dynamics::simulate(rate, vec({n0}), 0.0, 10.0, 1000))[0], ", ", flat(dynamics::simulate(rate, vec({n0}), 0.0, 14.0, 1400))[0]);
  }
}
