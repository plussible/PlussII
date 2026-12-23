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
  // the mass matrix M(q): how hard it is to accelerate each joint, and how the joints couple. Elbow straight, bent to 90 degrees, and folded back to 150 degrees
  for (double elbow : {0.0, 90.0, 150.0}) {
    const auto m = chain::mass_matrix(limb, vec({0.0, elbow * deg}));
    out.writeln("elbow ", std::vector<double>{elbow}, " degrees   M = ", flat(m));
  }
  // M is symmetric and positive definite for every pose: check on a batch of poses
  const auto elbow = pluss::series::linspace(0.0, 150.0 * deg, 6, pluss::ScalarType::Float64);
  const auto q = elbow.mul(0.0).unsqueeze(-1).unite(std::vector<pluss::Series>{elbow.unsqueeze(-1)}, 1);
  const auto m = chain::mass_matrix(limb, q);
  out.writeln("largest asymmetry over the batch ", m.sub(m.transpose(-1, -2)).abs().max().item<double>());
  out.writeln("shoulder inertia M11 along the batch ", flat(m.select(-2, 0).select(-1, 0)));
  out.writeln("determinant along the batch          ", flat(m.select(-2, 0).select(-1, 0).mul(m.select(-2, 1).select(-1, 1)).sub(m.select(-2, 0).select(-1, 1).square())));
}
