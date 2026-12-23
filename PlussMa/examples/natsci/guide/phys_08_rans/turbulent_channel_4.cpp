#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace rans = natsci::physics::fluids::rans;

// the value of a profile at wall distance y+, interpolated between the two cells that surround it
static double at_yplus(const pluss::Series &y, const pluss::Series &f, double re_tau, double yplus) {
  const auto yv = y.host<double>(), fv = f.host<double>();
  for (std::size_t i = 1; i < yv.size(); ++i)
    if (yv[i] * re_tau >= yplus) {
      const double t = (yplus - yv[i - 1] * re_tau) / ((yv[i] - yv[i - 1]) * re_tau);
      return fv[i - 1] + t * (fv[i] - fv[i - 1]);
    }
  return fv.back();
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // 1. a run that is stopped too early reports that it has not converged, with the profile it had reached: check `converged` before trusting the numbers
  rans::ChannelOptions short_run;
  short_run.max_iterations = 100;
  const auto early = rans::solve_channel(short_run);
  out.writeln("100 iterations: converged = ", early.converged ? "yes" : "no", ", centreline U+ ", early.velocity.select(0, short_run.cells - 1).item<double>());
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
