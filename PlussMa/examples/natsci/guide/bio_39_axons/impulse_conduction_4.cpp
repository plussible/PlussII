#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace dynamics = common::dynamics;
namespace membrane = natsci::biology::biophysics::membrane;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
// a ring of n nodes, dx centimetres apart (the grid stores the spacing as a plain number, so the length unit is whatever the model uses: here cm)
static spatial::PeriodicGrid ring(std::int64_t n, double dx) { const auto h = common::ScalarQuantity<common::Length>::from_si(dx); return spatial::make_periodic_grid({n}, {h}); }
// the resting state of every node, with the first few nodes depolarised to start a pulse
static pluss::Series start_state(std::int64_t n, std::int64_t kick) {
  const auto rest = membrane::hodgkin_huxley_rest(vec({0.0}));                    // (V, m, h, n) at rest
  auto s = rest.reshape({4, 1}).expand({4, n}, true).contiguous();
  auto v = flat(s.select(0, 0)); for (std::int64_t i = 0; i < kick; ++i) v[i] = 40.0;
  return pluss::series::make(v).to(pluss::ScalarType::Float64).unsqueeze(0).unite(std::vector<pluss::Series>{s.slice(0, 1, 4, 1)}, 0);
}
// position (in cm) of the largest voltage on the right half of the ring
static double front(const pluss::Series &s, std::int64_t n, double dx) {
  const auto v = flat(s.select(0, 0)); std::int64_t best = n / 2; double top = -1e9;
  for (std::int64_t i = 0; i < n / 2; ++i) if (v[i] > top) { top = v[i]; best = i; }
  return best * dx;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const std::int64_t n = 400;
  const double dx = 0.02, radius = 0.0238, ra = 35.4;
  const auto grid = ring(n, dx);
  out.writeln("largest stable step = ", membrane::axon_max_stable_dt(radius, ra, grid), " ms");
  const auto s = start_state(n, 20);
  const auto fine = membrane::simulate_axon(s, radius, ra, grid, 0.0, 1.0, 2000);        // step 0.0005 ms
  out.writeln("step 0.0005 ms: voltage at node 50 after 1 ms = ", flat(fine.select(0, 0))[50]);
  try {
    membrane::simulate_axon(s, radius, ra, grid, 0.0, 1.0, 200);                          // step 0.005 ms
  } catch (const pluss::Error &e) { out.writeln("step 0.005 ms: error: ", e.message()); }
  // the four variables sit on the second-to-last axis: [4, nodes], not [nodes, 4]
  try {
    membrane::hodgkin_huxley_axon_rate(s.transpose(0, 1), radius, ra, grid);
  } catch (const pluss::Error &e) { out.writeln("layout [nodes, 4]: error: ", e.message()); }
}
