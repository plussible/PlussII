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
  rans::ChannelOptions options;  // Spalart-Allmaras at Re_tau = 1000 on 160 cells, with the cells clustered at the wall
  const auto result = rans::solve_channel(options);
  out.writeln("converged: ", result.converged ? "yes" : "no", " after ", result.iterations, " iterations");
  out.writeln("residual of the velocity change per iteration ", result.residual, PrintOptions{}.sci(2).with_sep(""));
  out.writeln("  y+      U+     nu_t/nu    log law");
  for (double yp : {2.0, 5.0, 30.0, 100.0, 300.0, 800.0}) {
    const auto u = at_yplus(result.y, result.velocity, 1000.0, yp);
    const auto nut = at_yplus(result.y, result.eddy_viscosity, 1000.0, yp).mul(1000.0);
    out.writeln(yp, "   ", u, "   ", nut, "   ", yp < 11.0 ? yp : std::log(yp) / 0.41 + 5.2);
  }
  out.writeln("velocity at the centreline (U+) ", result.velocity.reshape({result.velocity.numel()}).select(0, options.cells - 1));
}
