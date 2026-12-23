#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double deg = std::numbers::pi / 180.0;
  // an orbit with eccentricity 0.5: five true anomalies, from perigee to apogee
  const auto nu = vec({0.0, 45.0 * deg, 90.0 * deg, 135.0 * deg, 180.0 * deg});
  const auto ecc = vec({0.5, 0.5, 0.5, 0.5, 0.5});
  const auto mean = astro::to_mean(ecc, nu);
  out.writeln("true anomaly (deg) = ", flat(nu.div(deg)));
  out.writeln("mean anomaly (deg) = ", flat(mean.div(deg)));
  // the same angles for a nearly circular orbit: the two anomalies hardly differ
  const auto round = astro::to_mean(vec({0.01, 0.01, 0.01, 0.01, 0.01}), nu);
  out.writeln("mean anomaly, e = 0.01 (deg) = ", flat(round.div(deg)));
  // and back: solve Kepler's equation for the eccentric anomaly, then convert to the true anomaly
  const auto solved = astro::solve_mean(ecc, mean);
  out.writeln("eccentric anomaly (deg) = ", flat(solved.anomaly.div(deg)));
  out.writeln("true anomaly again (deg) = ", flat(astro::to_true(ecc, solved.anomaly).div(deg)));
  out.writeln("Newton steps = ", solved.steps, ", all converged = ", solved.converged.all().item<bool>() ? "yes" : "no");
}
