#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace rans = natsci::physics::fluids::rans;

// the value of a profile at wall distance y+, interpolated between the two cells that surround it
// the value of f where y+ = y Re_tau reaches yplus, interpolated between the two cells around it
static pluss::Series at_yplus(const pluss::Series &y, const pluss::Series &f, double re_tau, double yplus) {
  const auto wall_units = y.mul(re_tau);
  const auto reached = wall_units.ge(yplus);
  if (!reached.any().item<bool>()) return f.select(0, f.numel() - 1);
  const auto i = std::max<std::int64_t>(reached.to(pluss::ScalarType::Float64).argmax().item<std::int64_t>(), 1);
  const auto below = wall_units.select(0, i - 1), above = wall_units.select(0, i);
  const auto t = below.neg().add(yplus).div(above.sub(below));
  return f.select(0, i - 1).add(t.mul(f.select(0, i).sub(f.select(0, i - 1))));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // 1. a run that is stopped too early reports that it has not converged, with the profile it had reached: check `converged` before trusting the numbers
  rans::ChannelOptions short_run;
  short_run.max_iterations = 100;
  const auto early = rans::solve_channel(short_run);
  out.writeln("100 iterations: converged = ", early.converged ? "yes" : "no", ", centreline U+ ", early.velocity.select(0, short_run.cells - 1));
  out.writeln("   the velocity was still changing per iteration by ", early.residual, PrintOptions{}.sci(2).with_sep(""));
  // 2. the problem is checked before it starts
  rans::ChannelOptions coarse;
  coarse.cells = 8;
  try {
    (void)rans::solve_channel(coarse);
  } catch (const pluss::Error &e) {
    out.writeln("8 cells: ", e.message());
  }
  rans::ChannelOptions laminar;
  laminar.friction_reynolds = 0.5;
  try {
    (void)rans::solve_channel(laminar);
  } catch (const pluss::Error &e) {
    out.writeln("Re_tau = 0.5: ", e.message());
  }
}
