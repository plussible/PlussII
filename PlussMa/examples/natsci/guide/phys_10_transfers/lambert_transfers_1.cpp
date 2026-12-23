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
  const double km = 1000.0;
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(398600.0 * km * km * km);
  // two points on an orbit around the Earth and one hour to get from the first to the second
  const auto start = Len::from_si(vec({5000.0 * km, 10000.0 * km, 2100.0 * km}));
  const auto finish = Len::from_si(vec({-14600.0 * km, 2500.0 * km, 7000.0 * km}));
  const auto flight = common::ScalarQuantity<common::Time>::from_si(3600.0);
  const auto transfer = astro::lambert(start, finish, flight, mu);
  out.writeln("departure velocity (km/s) = ", flat(transfer.depart.si_value().div(km)));
  out.writeln("arrival velocity (km/s)   = ", flat(transfer.arrive.si_value().div(km)));
  out.writeln("iterations = ", transfer.steps, ", residual = ", flat(transfer.residual), ", converged = ", transfer.converged.item<bool>() ? "yes" : "no");
  // check by flying the departure state for one hour with the Kepler propagator
  const auto reached = astro::advance(astro::make_state(start, transfer.depart), flight, mu);
  out.writeln("distance from the requested end point (m) = ", flat(reached.state.position().si_value().sub(finish.si_value()).norm(2.0, -1, false)));
  out.writeln("arrival velocity mismatch (m/s)           = ", flat(reached.state.velocity().si_value().sub(transfer.arrive.si_value()).norm(2.0, -1, false)));
}
