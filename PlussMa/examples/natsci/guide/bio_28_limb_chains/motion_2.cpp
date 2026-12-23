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
  // release the arm from rest, held out horizontally, with no muscle torque: forward dynamics gives the accelerations
  const auto q = vec({0.0, 0.0}), zero = vec({0.0, 0.0});
  const auto accel = chain::forward_dynamics(limb, q, zero, zero);
  out.writeln("released from rest: (shoulder, elbow) acceleration [rad/s^2] ", flat(accel));
  // check: M qddot + h = tau with tau = 0
  const auto m = chain::mass_matrix(limb, q);
  out.writeln("M qddot + h (should be 0)                                     ", flat(m.matmul(accel.unsqueeze(-1)).squeeze(-1).add(chain::bias_forces(limb, q, zero))));
  // apply only the shoulder part of the holding torque and leave the elbow without a muscle torque
  const auto hold = chain::inverse_dynamics(limb, q, zero, zero);
  const auto tau = vec({flat(hold)[0], 0.0});
  out.writeln("shoulder torque only: accelerations                          ", flat(chain::forward_dynamics(limb, q, zero, tau)));
  // inverse and forward are each other's inverse: take the torques needed for chosen accelerations and ask for the accelerations back
  const auto wanted = vec({2.0, -1.0});
  const auto need = chain::inverse_dynamics(limb, q, zero, wanted);
  out.writeln("torque needed for accelerations (2, -1)                       ", flat(need));
  out.writeln("accelerations that torque produces                            ", flat(chain::forward_dynamics(limb, q, zero, need)));
}
