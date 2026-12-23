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
  // seven arm poses at once: the shoulder swings from 0 to 90 degrees while the elbow stays at 60 degrees. q has shape [poses, 2]
  const auto shoulder = pluss::series::linspace(0.0, 90.0 * deg, 7, pluss::ScalarType::Float64);
  const auto q = shoulder.unsqueeze(-1).unite(std::vector<pluss::Series>{shoulder.mul(0.0).add(60.0 * deg).unsqueeze(-1)}, 1);
  const auto k = chain::forward_kinematics(limb, q);
  out.writeln("shoulder angle (degrees)   ", flat(shoulder.div(deg)));
  out.writeln("hand x                     ", flat(k.joint_x.select(1, 2)));
  out.writeln("hand y                     ", flat(k.joint_y.select(1, 2)));
  // distance of the hand from the shoulder
  out.writeln("reach                      ", flat(k.joint_x.select(1, 2).square().add(k.joint_y.select(1, 2).square()).sqrt()));
}
