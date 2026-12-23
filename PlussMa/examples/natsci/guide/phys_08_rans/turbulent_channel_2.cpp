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
  const double re_tau = 1000.0;
  out.writeln("   y+     SA: U+   nu_t/nu    SST: U+   nu_t/nu");
  rans::ChannelOptions sa, sst;
  sst.model = rans::Model::KOmegaSST;
  const auto a = rans::solve_channel(sa), b = rans::solve_channel(sst);
  for (double yp : {5.0, 30.0, 100.0, 300.0, 800.0})
    out.writeln(yp, "   ", at_yplus(a.y, a.velocity, re_tau, yp), "   ", at_yplus(a.y, a.eddy_viscosity, re_tau, yp).mul(re_tau), "      ", at_yplus(b.y, b.velocity, re_tau, yp), "   ", at_yplus(b.y, b.eddy_viscosity, re_tau, yp).mul(re_tau));
  out.writeln("centreline U+: SA ", a.velocity.select(0, sa.cells - 1), ", SST ", b.velocity.select(0, sst.cells - 1));
  out.writeln("iterations: SA ", a.iterations, ", SST ", b.iterations, "; the SST run also carries k and omega, SA carries nu~:");
  out.writeln("  SA has nu~: ", a.nu_tilde.defined() ? "yes" : "no", ", k: ", a.k.defined() ? "yes" : "no", "; SST has nu~: ", b.nu_tilde.defined() ? "yes" : "no", ", k: ", b.k.defined() ? "yes" : "no", ", omega: ", b.omega.defined() ? "yes" : "no");
}
