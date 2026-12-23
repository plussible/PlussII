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

// advance the axon 0.05 ms at a time and return the times at which the voltage first passes 50 mV at two nodes
static std::pair<double, double> crossing_times(double radius, double ra, const spatial::PeriodicGrid &grid, pluss::Series s, std::int64_t first, std::int64_t second, double dt) {
  double t = 0.0, t_first = -1.0, t_second = -1.0;
  while (t < 12.0 && t_second < 0.0) {
    s = membrane::simulate_axon(s, radius, ra, grid, t, t + 0.05, static_cast<std::int64_t>(0.05 / dt) + 1);
    t += 0.05;
    const auto v = flat(s.select(0, 0));
    if (t_first < 0.0 && v[first] > 50.0) t_first = t;
    if (t_second < 0.0 && v[second] > 50.0) t_second = t;
  }
  return {t_first, t_second};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // the same axon at three radii: the pulse is timed at 2 cm and at 4 cm from the stimulated end, and the speed is the distance over the time between them
  const std::int64_t n = 800;
  const double dx = 0.02, ra = 35.4;
  const auto grid = ring(n, dx);
  for (double radius : {0.0119, 0.0238, 0.0476}) {
    const double dt = 0.25 * dx * dx / (1000.0 * radius / (2.0 * ra));
    const auto [t2, t4] = crossing_times(radius, ra, grid, start_state(n, 40), 100, 200, dt);       // nodes 100 and 200 are 2 cm and 4 cm along
    const double speed = 2.0 / (t4 - t2) * 10.0;
    out.writeln("radius ", radius, " cm: crossing times ", t2, " and ", t4, " ms, speed ", speed, " m/s, speed / sqrt(radius) = ", speed / std::sqrt(radius));
  }
}
