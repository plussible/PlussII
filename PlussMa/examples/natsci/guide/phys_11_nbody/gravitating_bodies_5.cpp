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
  return pluss::ma::natsci::physics::mechanics::make(Mass::from_si(vec({1.0, 1.0, 1.0})),
                         Len::from_si(vec({0.97000436, -0.24308753, 0.0, -0.97000436, 0.24308753, 0.0, 0.0, 0.0, 0.0}, {3, 3})),
                         Spd::from_si(vec({0.46620369, 0.43236573, 0.0, 0.46620369, 0.43236573, 0.0, -0.93240737, -0.86473146, 0.0}, {3, 3})));
}
static const auto G = common::ScalarQuantity<common::GravitationalConstant>::from_si(1.0);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto step = common::ScalarQuantity<common::Time>::from_si(0.001);
  // a body with a negative mass, and bodies with no mass at all
  try { (void)pluss::ma::natsci::physics::mechanics::make(Mass::from_si(vec({1.0, -1.0})), Len::from_si(vec({0, 0, 0, 1, 0, 0}, {2, 3})), Spd::from_si(vec({0, 0, 0, 0, 1, 0}, {2, 3}))); }
  catch (const pluss::Error &e) { out.writeln("negative mass: ", e.message()); }
  try { (void)pluss::ma::natsci::physics::mechanics::make(Mass::from_si(vec({0.0, 0.0})), Len::from_si(vec({0, 0, 0, 1, 0, 0}, {2, 3})), Spd::from_si(vec({0, 0, 0, 0, 1, 0}, {2, 3}))); }
  catch (const pluss::Error &e) { out.writeln("no mass: ", e.message()); }
  // positions in two dimensions: angular momentum needs three axes
  const auto flat_bodies = pluss::ma::natsci::physics::mechanics::make(Mass::from_si(vec({1.0, 1.0})), Len::from_si(vec({0, 0, 1, 0}, {2, 2})), Spd::from_si(vec({0, 0, 0, 1}, {2, 2})));
  try { (void)pluss::ma::natsci::physics::mechanics::angular_momentum(flat_bodies); }
  catch (const pluss::Error &e) { out.writeln("two axes: ", e.message()); }
  // a step that is zero, and a negative softening length
  try { (void)pluss::ma::natsci::physics::mechanics::gravity_step(flat_bodies, common::ScalarQuantity<common::Time>::from_si(0.0), G); }
  catch (const pluss::Error &e) { out.writeln("zero step: ", e.message()); }
  try { (void)pluss::ma::natsci::physics::mechanics::gravity(flat_bodies, G, common::ScalarQuantity<common::Length>::from_si(-0.1)); }
  catch (const pluss::Error &e) { out.writeln("negative softening: ", e.message()); }
  // a step that is too large for a close pair: energy grows instead of staying put
  auto pair = pluss::ma::natsci::physics::mechanics::make(Mass::from_si(vec({1.0, 1.0})), Len::from_si(vec({-0.5, 0, 0, 0.5, 0, 0}, {2, 3})), Spd::from_si(vec({0, -0.3, 0, 0, 0.3, 0}, {2, 3})));
  const double e0 = flat(pluss::ma::natsci::physics::mechanics::total_energy(pair, G).si_value())[0];
  for (double dt : {0.001, 0.05, 0.25}) {
    auto b = pair;
    for (int i = 0; i < static_cast<int>(40.0 / dt); ++i) b = pluss::ma::natsci::physics::mechanics::gravity_step(b, common::ScalarQuantity<common::Time>::from_si(dt), G);
    out.writeln("step ", dt, ": energy changed from ", e0, " to ", flat(pluss::ma::natsci::physics::mechanics::total_energy(b, G).si_value())[0]);
  }
}
