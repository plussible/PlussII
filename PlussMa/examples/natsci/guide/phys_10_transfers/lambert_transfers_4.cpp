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
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(1.0);
  const auto start = Len::from_si(vec({1.0, 0.0, 0.0}));
  // an exactly opposite point: every plane through the two points fits
  try { (void)astro::lambert(start, Len::from_si(vec({-2.0, 0.0, 0.0})), common::ScalarQuantity<common::Time>::from_si(3.0), mu); }
  catch (const pluss::Error &e) { out.writeln("opposite points: ", e.message()); }
  // a flight time of zero
  try { (void)astro::lambert(start, Len::from_si(vec({0.0, 1.0, 0.0})), common::ScalarQuantity<common::Time>::from_si(0.0), mu); }
  catch (const pluss::Error &e) { out.writeln("zero flight time: ", e.message()); }
  // a normal that lies in the plane of the two points cannot decide the sense
  try { (void)astro::lambert(start, Len::from_si(vec({0.0, 1.0, 0.0})), common::ScalarQuantity<common::Time>::from_si(1.0), mu,
                             common::SeriesQuantity<common::Dimensionless>::from_si(vec({1.0, 0.0, 0.0}))); }
  catch (const pluss::Error &e) { out.writeln("normal in the plane: ", e.message()); }
  // a solver that is given too few iterations says so instead of returning a wrong answer
  astro::LambertOptions few;
  few.max_steps = 1;
  few.tolerance = 1e-15;
  try { (void)astro::lambert(start, Len::from_si(vec({0.0, 1.0, 0.0})), common::ScalarQuantity<common::Time>::from_si(3.0), mu, few); }
  catch (const pluss::Error &e) { out.writeln("one iteration: ", e.message()); }
  few.strict = false;
  const auto lax = astro::lambert(start, Len::from_si(vec({0.0, 1.0, 0.0})), common::ScalarQuantity<common::Time>::from_si(3.0), mu, few);
  out.writeln("strict = false: converged = ", lax.converged.item<bool>() ? "yes" : "no", ", iterations used = ", lax.steps);
}
