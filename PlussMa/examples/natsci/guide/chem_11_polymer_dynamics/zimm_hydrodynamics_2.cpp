#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // relaxation times of the slowest mode in units zeta b^2 / (3 kT): Rouse against Zimm (h* = 0.25) as the chain grows
  const auto zeta = vec({3.0});  // so that zeta b^2 / (3 kT) = 1 with b = kT = 1
  for (const std::int64_t n : {25, 50, 100, 200}) {
    const double rouse = pd::rouse_relaxation_times(n, zeta, 1.0, 1.0).reshape({-1}).select(0, 0).item<double>();
    const double zimm = pd::zimm_relaxation_times(n, 0.25, 3.0, 1.0, 1.0).reshape({-1}).select(0, 0).item<double>();
    out.writeln("N = ", n, "   tau_1 Rouse = ", rouse, "   Zimm = ", zimm, "   ratio = ", rouse / zimm);
  }
  // the exponent of the growth of tau_1 with chain length: 2 for Rouse, about 3/2 for Zimm
  const auto exponent = [&](bool zimm) {
    const auto t = [&](std::int64_t n) { return zimm ? pd::zimm_relaxation_times(n, 0.25, 3.0, 1.0, 1.0).reshape({-1}).select(0, 0).item<double>() : pd::rouse_relaxation_times(n, zeta, 1.0, 1.0).reshape({-1}).select(0, 0).item<double>(); };
    return std::log(t(400) / t(200)) / std::log(2.0);
  };
  out.writeln("exponent of tau_1 between N = 200 and 400:  Rouse ", exponent(false), "   Zimm ", exponent(true));
}
