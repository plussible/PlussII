#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // a chain of N beads has N - 1 internal modes, because the zeroth mode is the translation of the whole chain.
  // At t = 0 every one of them still carries kT, so G(0) = c kT (N - 1): the modulus is 49 and not 50 for 50 beads.
  const auto zeta = vec({1.0});
  const auto tau = pd::rouse_relaxation_times(50, zeta, 1.0, 1.0);
  out.writeln("number of relaxation times  ", tau.size(-1));
  out.writeln("G(0) / (c kT)               ", flat(pd::rouse_modulus(vec({0.0}), tau, 1.0, 1.0)));
  // the same chain described by 49 bonds instead of 50 beads has one mode fewer
  const auto tau49 = pd::rouse_relaxation_times(49, zeta, 1.0, 1.0);
  out.writeln("G(0) / (c kT), 49 beads     ", flat(pd::rouse_modulus(vec({0.0}), tau49, 1.0, 1.0)));
}
