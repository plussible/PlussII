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
  // joint angles are relative: the shoulder at 30 degrees above horizontal, the elbow bent a further 45 degrees
  const auto q = vec({30.0 * deg, 45.0 * deg});
  const auto k = chain::forward_kinematics(limb, q);
  out.writeln("links                         ", std::vector<double>{static_cast<double>(limb.links())});
  out.writeln("joint x (base, elbow, hand)   ", flat(k.joint_x));
  out.writeln("joint y (base, elbow, hand)   ", flat(k.joint_y));
  out.writeln("centre of mass x              ", flat(k.com_x));
  out.writeln("centre of mass y              ", flat(k.com_y));
  // absolute angle of the forearm is the sum of the two relative angles: 75 degrees, so the hand is 0.25 m from the elbow along that direction
  const auto jx = flat(k.joint_x), jy = flat(k.joint_y);
  out.writeln("forearm length from the joints ", std::vector<double>{std::hypot(jx[2] - jx[1], jy[2] - jy[1])});
  out.writeln("forearm direction (degrees)    ", std::vector<double>{std::atan2(jy[2] - jy[1], jx[2] - jx[1]) / deg});
}
