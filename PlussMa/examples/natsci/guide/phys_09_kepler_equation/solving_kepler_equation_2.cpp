#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // the hard case for Kepler's equation: a mean anomaly of 0.1 rad on orbits of growing eccentricity
  const auto ecc = vec({0.0, 0.5, 0.9, 0.99, 0.999});
  const auto mean = vec({0.1, 0.1, 0.1, 0.1, 0.1});
  const auto solved = astro::solve_mean(ecc, mean);
  out.writeln("eccentricity       = ", ecc);
  out.writeln("eccentric anomaly  = ", solved.anomaly);
  out.writeln("residual           = ", solved.residual);
  out.writeln("converged          = ", solved.converged.to(pluss::ScalarType::Float64));
  // a loose tolerance and a small step budget make the solver stop earlier
  astro::KeplerOptions loose;
  loose.tolerance = 1e-4;
  loose.max_steps = 8;
  const auto quick = astro::solve_mean(ecc, mean, loose);
  out.writeln("steps with tolerance 1e-13 / 1e-4 = ", solved.steps, " / ", quick.steps);
  // a mean anomaly one full turn further gives an eccentric anomaly one full turn further
  const auto turned = astro::solve_mean(vec({0.5}), vec({0.1 + 2.0 * std::numbers::pi}));
  out.writeln("eccentric anomaly after one extra turn (e = 0.5) = ", turned.anomaly, " (compare ", astro::solve_mean(vec({0.5}), vec({0.1})).anomaly, ")");
}
