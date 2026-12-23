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
  // a puff needs a positive time and a positive diffusion coefficient; a growth rate must be positive too
  try { (void)diffusion::heat_kernel(vec({1.0}), 1.0, 0.0, 2); } catch (const pluss::Error &e) { out.writeln("time 0:              ", e.message()); }
  try { (void)diffusion::heat_kernel(vec({1.0}), -1.0, 1.0, 2); } catch (const pluss::Error &e) { out.writeln("negative D:          ", e.message()); }
  try { (void)diffusion::fisher_kpp_min_speed(1.0, -0.5); } catch (const pluss::Error &e) { out.writeln("negative growth rate: ", e.message()); }
  // the explicit stepper needs steps small enough for the grid: 50 cells of width 0.2, D = 1
  const auto grid = spatial::box({50}, {10.0});
  out.writeln("largest stable step for D = 1: ", spatial::max_stable_dt(grid, 1.0), " (RK4 tolerates about 1.39 times that)");
  std::vector<double> bump(50, 0.0); bump[25] = 1.0;
  const auto no_growth = [](const pluss::Series &v) { return diffusion::fisher_kpp_reaction(v, 0.0); };
  for (std::int64_t steps : {5, 500}) {
    try {
      const auto u = spatial::integrate(vec(bump).reshape({1, 50}), vec({1.0}), grid, no_growth, 0.0, 5.0, steps);
      out.writeln(steps, " steps over 5 time units: largest density ", flat(u.max())[0]);
    } catch (const pluss::Error &e) { out.writeln(steps, " steps over 5 time units: ", e.message()); }
  }
}
