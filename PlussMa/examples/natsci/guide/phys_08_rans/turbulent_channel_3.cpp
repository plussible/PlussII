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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // in a channel driven by a unit pressure gradient the total stress is exactly 1 - y, whatever the model: (nu + nu_t) dU/dy = 1 - y
  rans::ChannelOptions options;
  const auto r = rans::solve_channel(options);
  const auto exact = r.y.mul(-1.0).add(1.0);
  out.writeln("   y        total stress   1 - y");
  for (std::int64_t i : {10, 40, 80, 120, 150})
    out.writeln(r.y.select(0, i).item<double>(), "   ", r.total_stress.select(0, i).item<double>(), "        ", exact.select(0, i).item<double>());
  out.writeln("largest departure from 1 - y over the lower 150 cells: ", r.total_stress.sub(exact).abs().slice(0, 0, 150).max().item<double>());
  // the viscosity makes up the whole stress at the wall and nearly none of it by mid-channel: the share of the stress carried by the eddy viscosity
  out.writeln("share of the stress carried by the model at y+ = 5, 30, 100, 500:");
  for (double yp : {5.0, 30.0, 100.0, 500.0}) {
    const double nut_ratio = at_yplus(r.y, r.eddy_viscosity, 1000.0, yp) * 1000.0;
    out.writeln("  y+ = ", yp, ": ", nut_ratio / (1.0 + nut_ratio));
  }
}
