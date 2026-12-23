#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace muscle = biology::biomechanics::muscle;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // activation follows the neural excitation with a different speed up and down: the rate at activation 0.2, 0.5, 0.8 for full excitation and for none
  muscle::Params p;
  const auto activation = vec({0.2, 0.5, 0.8});
  out.writeln("activation                    ", flat(activation));
  out.writeln("rate with full excitation     ", flat(muscle::activation_rate(activation, vec({1.0, 1.0, 1.0}), p)));
  out.writeln("rate with no excitation       ", flat(muscle::activation_rate(activation, vec({0.0, 0.0, 0.0}), p)));
  // an activation pulse followed through time by explicit Euler steps of 1 ms
  double a = 0.0;
  for (int ms = 1; ms <= 200; ++ms) {
    const double e = ms <= 100 ? 1.0 : 0.0;
    a += 0.001 * flat(muscle::activation_rate(vec({a}), vec({e}), p))[0];
    if (ms == 20 || ms == 50 || ms == 100 || ms == 150 || ms == 200) out.writeln("t = ", ms, " ms: excitation ", e, ", activation ", a);
  }
}
