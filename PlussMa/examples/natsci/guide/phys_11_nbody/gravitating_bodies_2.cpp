#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace mechanics = natsci::physics::mechanics;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v, std::vector<std::int64_t> shape = {}) { auto s = shape.empty() ? pluss::series::make(v) : pluss::series::make(v, shape); return s.to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
using Mass = common::SeriesQuantity<common::Mass>;
using Len = common::SeriesQuantity<common::Length>;
using Spd = common::SeriesQuantity<common::Speed>;
// the figure-eight orbit of three equal masses, in units where G = 1 and every mass is 1
static mechanics::Bodies figure_eight() {
  return mechanics::make(Mass::from_si(vec({1.0, 1.0, 1.0})),
                         Len::from_si(vec({0.97000436, -0.24308753, 0.0, -0.97000436, 0.24308753, 0.0, 0.0, 0.0, 0.0}, {3, 3})),
                         Spd::from_si(vec({0.46620369, 0.43236573, 0.0, 0.46620369, 0.43236573, 0.0, -0.93240737, -0.86473146, 0.0}, {3, 3})));
}
static const auto G = common::ScalarQuantity<common::GravitationalConstant>::from_si(1.0);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  const double period = 6.32591398;
  const double e0 = flat(mechanics::total_energy(figure_eight(), G).si_value())[0];
  for (int steps : {200, 800, 3200}) {
    auto bodies = figure_eight();
    const auto dt = common::ScalarQuantity<common::Time>::from_si(period / steps);
    double worst = 0.0;
    for (int i = 0; i < steps; ++i) {
      bodies = mechanics::gravity_step(bodies, dt, G);
      worst = std::max(worst, std::abs(flat(mechanics::total_energy(bodies, G).si_value())[0] - e0));
    }
    const auto first = flat(bodies.position().si_value());
    out.writeln(steps, " steps: body 1 after one period = ", std::vector<double>{first[0], first[1]}, " (started at 0.970004, -0.243088), largest energy error = ", worst);
  }
}
