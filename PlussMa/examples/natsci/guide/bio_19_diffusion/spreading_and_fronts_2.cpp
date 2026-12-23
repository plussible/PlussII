#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace diffusion = biology::biophysics::diffusion;
namespace spatial = biology::spatial;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // an advantageous gene or a growing population spreads as a front: Fisher-KPP, u_t = D u_xx + r u (1 - u). Minimum and exact-solution speeds, for a few D and r
  for (double d : {0.5, 1.0, 4.0}) for (double r : {0.25, 1.0})
    out.writeln("D = ", d, ", r = ", r, ": minimum speed 2 sqrt(D r) = ", diffusion::fisher_kpp_min_speed(d, r), ", speed of the exact front = ", diffusion::fisher_kpp_exact_speed(d, r));
  // the exact front (Ablowitz-Zeppetella) for D = 1, r = 1 at times 0, 5 and 10: positions where u = 0.5
  const auto x = vec({-10.0, 0.0, 5.0, 10.0, 15.0, 20.0, 30.0});
  out.writeln("x                        ", flat(x));
  for (double t : {0.0, 5.0, 10.0}) out.writeln("front at t = ", t, "        ", flat(diffusion::fisher_kpp_exact(x, t, 1.0, 1.0)));
}
