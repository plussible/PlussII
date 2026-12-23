#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
using Len = common::SeriesQuantity<common::Length>;
using Spd = common::SeriesQuantity<common::Speed>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double km = 1000.0, deg = std::numbers::pi / 180.0;
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  // a spacecraft on a circular orbit of radius 7000 km must reach a point at radius 20000 km, 120 degrees ahead in the same plane
  const double r1 = 7000.0 * km, r2 = 20000.0 * km, angle = 120.0 * deg;
  const std::vector<double> minutes = {40.0, 60.0, 90.0, 150.0, 300.0};
  const std::int64_t n = static_cast<std::int64_t>(minutes.size());
  std::vector<double> a, b, t;
  for (double m : minutes) {
    a.insert(a.end(), {r1, 0.0, 0.0});
    b.insert(b.end(), {r2 * std::cos(angle), r2 * std::sin(angle), 0.0});
    t.push_back(m * 60.0);
  }
  // one call solves all five flight times
  const auto transfer = astro::lambert(Len::from_si(pluss::series::make(a, {n, 3})), Len::from_si(pluss::series::make(b, {n, 3})),
                                       common::SeriesQuantity<common::Time>::from_si(vec(t)), mu);
  const double circular = std::sqrt(398600.4418 * km * km * km / r1);
  const auto speed = transfer.depart.si_value().norm(2.0, -1, false);
  const auto burn = transfer.depart.si_value().sub(vec({0.0, circular, 0.0})).norm(2.0, -1, false);
  out.writeln("flight time (min)       = ", flat(vec(minutes)));
  out.writeln("departure speed (km/s)  = ", flat(speed.div(km)));
  out.writeln("velocity change (km/s)  = ", flat(burn.div(km)));
  out.writeln("converged               = ", flat(transfer.converged.to(pluss::ScalarType::Float64)));
  out.writeln("circular speed at 7000 km (km/s) = ", circular / km);
}
