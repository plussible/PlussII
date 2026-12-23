#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace spatial = biology::spatial;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  const std::int64_t cells = 200;
  const double length = 40.0, D = 10.0;
  const auto grid = spatial::box({cells}, {length});
  std::vector<double> u0(cells, 0.0); u0[100] = 1.0 / (length / cells);
  const auto start = vec(u0).unsqueeze(0);
  out.writeln("largest stable step for D = ", D, " on this grid: ", spatial::max_stable_dt(grid, D));
  try {
    spatial::integrate(start, vec({D}), grid, nullptr, 0.0, 1.0, 10);        // dt = 0.1
  } catch (const pluss::Error &e) { out.writeln("error: ", e.message()); }
  const auto ok = spatial::integrate(start, vec({D}), grid, nullptr, 0.0, 1.0, 400);
  out.writeln("with 400 steps: amount ", ok.sum().item<double>() * grid.axes[0].spacing());
  // a one-dimensional array has no species axis: [cells] instead of [1, cells]
  try {
    spatial::integrate(vec(u0), vec({D}), grid, nullptr, 0.0, 1.0, 400);
  } catch (const pluss::Error &e) { out.writeln("error: ", e.message()); }
}
