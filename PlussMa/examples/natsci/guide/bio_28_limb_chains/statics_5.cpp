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
  // malformed limbs and states are rejected with a message
  try {
    chain::make(vec({2.0, -1.5}), vec({0.30, 0.25}), vec({0.13, 0.11}), vec({0.02, 0.01}));
  } catch (const pluss::Error &e) {
    out.writeln("negative mass: ", e.message());
  }
  try {
    chain::make(vec({2.0, 1.5}), vec({0.30}), vec({0.13, 0.11}), vec({0.02, 0.01}));
  } catch (const pluss::Error &e) {
    out.writeln("lengths of the wrong size: ", e.message());
  }
  const auto limb = arm();
  try {
    chain::inverse_dynamics(limb, vec({0.0, 0.0, 0.0}), vec({0.0, 0.0, 0.0}), vec({0.0, 0.0, 0.0}));
  } catch (const pluss::Error &e) {
    out.writeln("three joint angles for a two-link arm: ", e.message());
  }
}
