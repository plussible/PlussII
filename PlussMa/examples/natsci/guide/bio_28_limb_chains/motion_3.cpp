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
  // Coriolis and centrifugal forces: bias_forces h(q, qdot) at one pose for three joint speeds. With zero speed only gravity is left
  const auto q = vec({0.0, 60.0 * deg});
  for (double speed : {0.0, 2.0, 4.0})
    out.writeln("shoulder speed ", std::vector<double>{speed}, " rad/s   h = ", flat(chain::bias_forces(limb, q, vec({speed, 0.0}))));
  // the speed-dependent part is quadratic in the speeds: remove gravity (the speed-0 value) and divide by speed squared
  const auto h0 = flat(chain::bias_forces(limb, q, vec({0.0, 0.0})));
  for (double speed : {2.0, 4.0}) {
    const auto h = flat(chain::bias_forces(limb, q, vec({speed, 0.0})));
    out.writeln("(h - h0) / speed^2 at ", std::vector<double>{speed}, " ", std::vector<double>{(h[0] - h0[0]) / (speed * speed), (h[1] - h0[1]) / (speed * speed)});
  }
}
