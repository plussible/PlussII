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
  const double re_tau = 1000.0;
  out.writeln("   y+     SA: U+   nu_t/nu    SST: U+   nu_t/nu");
  rans::ChannelOptions sa, sst;
  sst.model = rans::Model::KOmegaSST;
  const auto a = rans::solve_channel(sa), b = rans::solve_channel(sst);
  for (double yp : {5.0, 30.0, 100.0, 300.0, 800.0})
    out.writeln(yp, "   ", at_yplus(a.y, a.velocity, re_tau, yp), "   ", at_yplus(a.y, a.eddy_viscosity, re_tau, yp) * re_tau, "      ", at_yplus(b.y, b.velocity, re_tau, yp), "   ", at_yplus(b.y, b.eddy_viscosity, re_tau, yp) * re_tau);
  out.writeln("centreline U+: SA ", a.velocity.select(0, sa.cells - 1).item<double>(), ", SST ", b.velocity.select(0, sst.cells - 1).item<double>());
  out.writeln("iterations: SA ", a.iterations, ", SST ", b.iterations, "; the SST run also carries k and omega, SA carries nu~:");
  out.writeln("  SA has nu~: ", a.nu_tilde.defined() ? "yes" : "no", ", k: ", a.k.defined() ? "yes" : "no", "; SST has nu~: ", b.nu_tilde.defined() ? "yes" : "no", ", k: ", b.k.defined() ? "yes" : "no", ", omega: ", b.omega.defined() ? "yes" : "no");
}
