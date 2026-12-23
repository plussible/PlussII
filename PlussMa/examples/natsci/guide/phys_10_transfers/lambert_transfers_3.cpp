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
  // canonical units: mu = 1, so a circular orbit of radius 1 has speed 1 and period 2 pi
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(1.0);
  const auto start = Len::from_si(vec({1.0, 0.0, 0.0}));
  const auto finish = Len::from_si(vec({0.0, 1.0, 0.0}));
  const auto quarter = common::ScalarQuantity<common::Time>::from_si(std::numbers::pi / 2.0);
  // a quarter of a circle counter-clockwise takes a quarter of the period
  const auto pro = astro::lambert(start, finish, quarter, mu);
  out.writeln("prograde, pi/2:   depart = ", flat(pro.depart.si_value()), ", arrive = ", flat(pro.arrive.si_value()));
  // the long way round, clockwise, to the same point takes three quarters of the period
  astro::LambertOptions clockwise;
  clockwise.sense = astro::OrbitSense::Retrograde;
  const auto retro = astro::lambert(start, finish, common::ScalarQuantity<common::Time>::from_si(3.0 * std::numbers::pi / 2.0), mu, clockwise);
  out.writeln("retrograde, 3pi/2: depart = ", flat(retro.depart.si_value()), ", arrive = ", flat(retro.arrive.si_value()));
  out.writeln("angular momentum, z component: prograde ", flat(start.si_value().cross(pro.depart.si_value(), -1))[2], ", retrograde ", flat(start.si_value().cross(retro.depart.si_value(), -1))[2]);
  // a target out of the plane: the sense is then decided by a reference normal, here pointing along -y
  const auto up = Len::from_si(vec({0.0, 0.0, 1.0}));
  const auto normal = common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0, -1.0, 0.0}));
  const auto tilted = astro::lambert(start, up, quarter, mu, normal);
  out.writeln("out of the plane: depart = ", flat(tilted.depart.si_value()), ", arrive = ", flat(tilted.arrive.si_value()));
}
