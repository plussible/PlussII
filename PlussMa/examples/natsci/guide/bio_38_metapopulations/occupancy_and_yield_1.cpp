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
  // Levins: the fraction p of occupied patches grows by colonisation c p (1 - p) and shrinks by extinction e p
  const double c = 0.4;
  for (double e : {0.1, 0.3, 0.5}) {
    const auto rate = [&](const pluss::Series &p) { return ecology::levins_rate(p, c, e); };
    const auto settled = dynamics::simulate(rate, vec({0.05}), 0.0, 200.0, 4000);
    out.writeln("extinction ", e, ": formula 1 - e/c = ", flat(ecology::levins_equilibrium(c, e, vec({0.0})))[0], ", simulated ", flat(settled)[0]);
  }
  // with the rescue effect extinction falls as more patches are occupied (rate e p (1 - p)): the net rate is (c - e) p (1 - p), so the metapopulation fills up or dies out
  for (double e : {0.3, 0.5}) {
    const auto rescue = [&](const pluss::Series &p) { return ecology::levins_rate(p, c, e, true); };
    out.writeln("rescue effect, extinction ", e, ": p after 200 time units ", flat(dynamics::simulate(rescue, vec({0.05}), 0.0, 200.0, 4000))[0]);
  }
}
