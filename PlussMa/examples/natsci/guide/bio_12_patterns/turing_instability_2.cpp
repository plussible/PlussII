#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace turing = biology::spatial::turing;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // Schnakenberg kinetics (a = 0.1, b = 0.9): the activator diffuses at 1, the inhibitor faster. How fast must the inhibitor be?
  const turing::Schnakenberg model{.a = 0.1, .b = 0.9};
  const auto like = vec({0.0});
  const auto steady = model.steady_state();
  out.writeln("uniform state (u, v) = (", steady.first, ", ", steady.second, ")");
  for (double ratio : {2.0, 5.0, 10.0, 20.0, 40.0}) {
    const auto c = turing::turing_conditions(model.jacobian(like), vec({1.0}), vec({ratio}));
    const bool pattern = flat(c.turing_unstable.to(pluss::ScalarType::Float64))[0] > 0.5;
    if (pattern) out.writeln("inhibitor ", ratio, " times faster: pattern forms, unstable band k^2 in [", flat(c.k2_lower)[0], ", ", flat(c.k2_upper)[0], "]");
    else out.writeln("inhibitor ", ratio, " times faster: no pattern");
  }
}
