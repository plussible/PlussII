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
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  const auto bodies = figure_eight();
  out.writeln("bodies = ", bodies.count(), ", axes = ", bodies.axes());
  out.writeln("total mass         = ", flat(mechanics::total_mass(bodies).si_value()));
  out.writeln("total momentum     = ", flat(mechanics::total_momentum(bodies).si_value()));
  out.writeln("centre of mass     = ", flat(mechanics::center(bodies).si_value()));
  out.writeln("kinetic energy     = ", flat(mechanics::total_kinetic(bodies).si_value()));
  out.writeln("potential energy   = ", flat(mechanics::potential_energy(bodies, G).si_value()));
  out.writeln("total energy       = ", flat(mechanics::total_energy(bodies, G).si_value()));
  out.writeln("angular momentum   = ", flat(mechanics::angular_momentum(bodies).si_value()));
  // the acceleration of each body: the pull of the other two
  out.writeln("acceleration (one row per body):");
  const auto a = flat(mechanics::gravity(bodies, G).si_value());
  for (int i = 0; i < 3; ++i) out.writeln("  ", std::vector<double>{a[3 * i], a[3 * i + 1], a[3 * i + 2]});
}
