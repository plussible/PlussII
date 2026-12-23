#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  const auto zeta = vec({1e-12});
  // a bead-spring chain needs at least two beads
  try { pd::rouse_relaxation_times(1, zeta, 1e-9, 4.114e-21); } catch (const pluss::Error &e) { out.writeln("one bead: ", e.message()); }
  // friction and thermal energy have to be positive
  try { pd::rouse_relaxation_times(20, vec({0.0}), 1e-9, 4.114e-21); } catch (const pluss::Error &e) { out.writeln("zero friction: ", e.message()); }
  try { pd::rouse_relaxation_times(20, zeta, 1e-9, -4.114e-21); } catch (const pluss::Error &e) { out.writeln("negative kT: ", e.message()); }
  try { pd::rouse_relaxation_times(20, zeta, 0.0, 4.114e-21); } catch (const pluss::Error &e) { out.writeln("zero bond length: ", e.message()); }
  try { pd::rouse_diffusion(20, vec({-1e-12}), 4.114e-21); } catch (const pluss::Error &e) { out.writeln("negative friction (D): ", e.message()); }
}
