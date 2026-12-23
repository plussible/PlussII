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
  // torques that hold the arm still (no velocity, no acceleration) against its own weight, for the arm stretched out horizontally and for the arm hanging down
  const auto zero = vec({0.0, 0.0});
  const auto horizontal = vec({0.0, 0.0}), hanging = vec({-M_PI / 2.0, 0.0}), bent = vec({0.0, M_PI / 2.0});
  out.writeln("horizontal, straight   tau (shoulder, elbow) = ", flat(chain::inverse_dynamics(limb, horizontal, zero, zero)));
  out.writeln("hanging straight down  tau (shoulder, elbow) = ", flat(chain::inverse_dynamics(limb, hanging, zero, zero)));
  out.writeln("horizontal, forearm up tau (shoulder, elbow) = ", flat(chain::inverse_dynamics(limb, bent, zero, zero)));
  // by hand for the horizontal arm: the elbow carries the forearm weight at its centre of mass, the shoulder carries both
  const double g = limb.gravity;
  const double elbow = 1.5 * g * 0.11, shoulder = 2.0 * g * 0.13 + 1.5 * g * (0.30 + 0.11);
  out.writeln("by hand (shoulder, elbow)  = ", std::vector<double>{shoulder, elbow});
}
