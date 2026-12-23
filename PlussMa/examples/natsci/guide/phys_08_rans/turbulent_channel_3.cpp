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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // in a channel driven by a unit pressure gradient the total stress is exactly 1 - y, whatever the model: (nu + nu_t) dU/dy = 1 - y
  rans::ChannelOptions options;
  const auto r = rans::solve_channel(options);
  const auto exact = r.y.mul(-1.0).add(1.0);
  out.writeln("   y        total stress   1 - y");
  for (std::int64_t i : {10, 40, 80, 120, 150})
    out.writeln(r.y.select(0, i), "   ", r.total_stress.select(0, i), "        ", exact.select(0, i));
  out.writeln("largest departure from 1 - y over the lower 150 cells: ", r.total_stress.sub(exact).abs().slice(0, 0, 150).max());
  // the viscosity makes up the whole stress at the wall and nearly none of it by mid-channel: the share of the stress carried by the eddy viscosity
  out.writeln("share of the stress carried by the model at y+ = 5, 30, 100, 500:");
  for (double yp : {5.0, 30.0, 100.0, 500.0}) {
    const auto nut_ratio = at_yplus(r.y, r.eddy_viscosity, 1000.0, yp).mul(1000.0);
    out.writeln("  y+ = ", yp, ": ", nut_ratio.div(nut_ratio.add(1.0)));
  }
}
