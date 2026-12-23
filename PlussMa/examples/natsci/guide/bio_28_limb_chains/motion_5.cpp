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
  // hold the forearm at 60 degrees against gravity with a proportional-derivative controller on both joints plus the holding torque.
  // tau = hold(q*) + kp (q* - q) - kd qdot. Start with the shoulder already at its target and the elbow straight.
  const auto target = vec({20.0 * deg, 60.0 * deg}), zero = vec({0.0, 0.0});
  const auto hold = chain::inverse_dynamics(limb, target, zero, zero);
  const double kp = 80.0, kd = 3.0;
  const auto torque = [&](double, const pluss::Series &q, const pluss::Series &qd) { return hold.add(target.sub(q).mul(kp)).sub(qd.mul(kd)); };
  const auto path = chain::simulate(limb, torque, vec({20.0 * deg, 0.0}), zero, 0.0, 2.0, 1000);
  for (std::size_t i : {0, 50, 125, 250, 500, 1000})
    out.writeln("t = ", std::vector<double>{path.times[i]}, "  joint angles (degrees) ", flat(path.q[i].div(deg)));
  out.writeln("final error (degrees)    ", flat(target.sub(path.q.back()).div(deg)));
}
