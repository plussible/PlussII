#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace chain = biology::biomechanics::chain;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
static const double deg = M_PI / 180.0;
// an arm of two links: upper arm (2.0 kg, 0.30 m) and forearm with hand (1.5 kg, 0.25 m); the centre of mass of each lies a little short of the middle
static chain::Chain arm() { return chain::make(vec({2.0, 1.5}), vec({0.30, 0.25}), vec({0.13, 0.11}), vec({0.02, 0.01})); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto limb = arm();
  // the same passive swing with too few steps: energy is not conserved when the step is too coarse
  const auto torque = [](double, const pluss::Series &, const pluss::Series &) { return vec({0.0, 0.0}); };
  const auto q0 = vec({0.0, 0.0}), qd0 = vec({0.0, 0.0});
  const double e0 = flat(chain::energy(limb, q0, qd0).total())[0];
  for (std::int64_t steps : {4, 10, 50, 200}) {
    const auto path = chain::simulate(limb, torque, q0, qd0, 0.0, 1.0, steps);
    const double e = flat(chain::energy(limb, path.q.back(), path.qd.back()).total())[0];
    out.writeln("steps ", std::vector<double>{static_cast<double>(steps)}, " energy drift after one second ", std::vector<double>{e - e0});
  }
}
