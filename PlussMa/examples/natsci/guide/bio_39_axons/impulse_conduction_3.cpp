#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace dynamics = common::dynamics;
namespace membrane = natsci::biology::biophysics::membrane;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
// a ring of n nodes, dx centimetres apart (the grid stores the spacing as a plain number, so the length unit is whatever the model uses: here cm)
static spatial::PeriodicGrid ring(std::int64_t n, double dx) { const auto h = common::ScalarQuantity<common::Length>::from_si(dx); return spatial::make_periodic_grid({n}, {h}); }
// the resting state of every node, with the first few nodes depolarised to start a pulse
static pluss::Series start_state(std::int64_t n, std::int64_t kick) {
  const auto rest = membrane::hodgkin_huxley_rest(vec({0.0}));                    // (V, m, h, n) at rest
  auto s = rest.reshape({4, 1}).expand({4, n}, true).contiguous();
  const auto v0 = s.select(0, 0).contiguous();
  const auto v = pluss::series::where(pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).lt(static_cast<double>(kick)), v0.mul(0.0).add(40.0), v0);
  return v.unsqueeze(0).unite(std::vector<pluss::Series>{s.slice(0, 1, 4, 1)}, 0);
}
// position (in cm) of the largest voltage on the right half of the ring
static double front(const pluss::Series &s, std::int64_t n, double dx) {
  return static_cast<double>(s.select(0, 0).slice(0, 0, n / 2, 1).argmax().item<std::int64_t>()) * dx;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a passive cable: length constant lambda = 0.1 cm, time constant tau = 2 ms, constant current injected at the middle node of a ring of 200 nodes
  const std::int64_t n = 200;
  const double dx = 0.01, lambda = 0.1, tau = 2.0;
  const auto grid = ring(n, dx);
  const auto input = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).eq(static_cast<double>(n / 2)).to(pluss::ScalarType::Float64).mul(1.0 / dx);   // unit current spread over the middle node
  const auto rate = [&](const pluss::Series &v) { return membrane::cable_rate(v, lambda, tau, grid, input); };
  const auto v = dynamics::simulate(rate, pluss::series::zeros({n}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64)), 0.0, 40.0, 8000);
  const auto v0 = v.select(0, n / 2);
  out.writeln("voltage at the injection site = ", v0);
  for (double d : {0.05, 0.1, 0.2, 0.3}) {
    const auto k = static_cast<std::int64_t>(std::llround(d / dx));
    out.writeln("distance ", d, " cm (", d / lambda, " lambda): relative voltage ", v.select(0, n / 2 + k).div(v0), ", exp(-x/lambda) = ", std::exp(-d / lambda));
  }
}
