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
  // the arm held out horizontally, now holding a 2 kg weight in the hand: the load is a force of (0, -2 g) newtons at the hand
  const double weight = 2.0 * limb.gravity;
  const auto q = vec({0.0, 0.0}), zero = vec({0.0, 0.0});
  const auto load = vec({0.0, -weight});
  const auto without = chain::inverse_dynamics(limb, q, zero, zero);
  const auto with = chain::inverse_dynamics(limb, q, zero, zero, load);
  out.writeln("torques without the weight (shoulder, elbow) ", flat(without));
  out.writeln("torques with the 2 kg weight                 ", flat(with));
  out.writeln("extra torque                                    ", flat(with.sub(without)));
  out.writeln("end_point_torques of the load alone             ", flat(chain::end_point_torques(limb, q, load)));
  // by hand: the weight acts at the hand, 0.25 m beyond the elbow and 0.55 m beyond the shoulder
  out.writeln("by hand (shoulder, elbow)                       ", std::vector<double>{weight * 0.55, weight * 0.25});
}
