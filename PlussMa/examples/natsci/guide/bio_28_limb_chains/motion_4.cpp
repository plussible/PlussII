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
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  const auto limb = arm();
  // a passive swing: release from horizontal with no muscle torque and integrate for one second. Energy should stay constant
  const auto torque = [](double, const pluss::Series &, const pluss::Series &) { return vec({0.0, 0.0}); };
  const auto q0 = vec({0.0, 0.0}), qd0 = vec({0.0, 0.0});
  const auto path = chain::simulate(limb, torque, q0, qd0, 0.0, 1.0, 200);
  for (std::size_t i : {0, 50, 100, 150, 200}) {
    const auto e = chain::energy(limb, path.q[i], path.qd[i]);
    out.writeln("t = ", std::vector<double>{path.times[i]}, " q ", flat(path.q[i]), "  kinetic ", flat(e.kinetic), "  potential ", flat(e.potential), "  total ", flat(e.total()));
  }
}
