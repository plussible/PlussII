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
  // fishing harder than r/q leaves a negative stock; asking for an unsustainable quota has no equilibrium to report
  const double r = 0.5, K = 100.0, q = 0.01;
  out.writeln("effort 40 (r/q = 50): stock ", flat(ecology::effort_equilibrium(r, K, q, 40.0, vec({0.0})))[0]);
  out.writeln("effort 80 (r/q = 50): stock ", flat(ecology::effort_equilibrium(r, K, q, 80.0, vec({0.0})))[0], ", yield ", flat(ecology::effort_yield(r, K, q, 80.0, vec({0.0})))[0]);
  const auto eq = ecology::constant_yield_equilibria(r, K, 20.0, vec({0.0}));
  out.writeln("quota 20 > r K / 4: exists ", flat(eq.exists)[0], ", stable stock ", flat(eq.stable)[0], ", unstable stock ", flat(eq.unstable)[0]);
}
