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
  rans::ChannelOptions options;  // Spalart-Allmaras at Re_tau = 1000 on 160 cells, with the cells clustered at the wall
  const auto result = rans::solve_channel(options);
  out.writeln("converged: ", result.converged ? "yes" : "no", " after ", result.iterations, " iterations");
  out.writeln("residual of the velocity change per iteration ", result.residual, PrintOptions{}.sci(2).with_sep(""));
  out.writeln("  y+      U+     nu_t/nu    log law");
  for (double yp : {2.0, 5.0, 30.0, 100.0, 300.0, 800.0}) {
    const double u = at_yplus(result.y, result.velocity, 1000.0, yp);
    const double nut = at_yplus(result.y, result.eddy_viscosity, 1000.0, yp) * 1000.0;
    out.writeln(yp, "   ", u, "   ", nut, "   ", yp < 11.0 ? yp : std::log(yp) / 0.41 + 5.2);
  }
  out.writeln("velocity at the centreline (U+) ", result.velocity.reshape({result.velocity.numel()}).select(0, options.cells - 1).item<double>());
}
