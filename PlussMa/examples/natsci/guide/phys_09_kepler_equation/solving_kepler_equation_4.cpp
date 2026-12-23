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
  // the hyperbolic branch of Kepler's equation works, but a hyperbola has no period
  const auto h = pluss::ma::natsci::physics::astro::solve_mean(vec({1.5}), vec({3.0}));
  out.writeln("hyperbolic anomaly for e = 1.5, M = 3: ", flat(h.anomaly), ", true anomaly (deg): ", flat(pluss::ma::natsci::physics::astro::to_true(vec({1.5}), h.anomaly).mul(180.0 / std::numbers::pi)));
  const auto mu = common::ScalarQuantity<pluss::ma::natsci::physics::astro::GravParam>::from_si(3.986004418e14);
  const auto open = pluss::ma::natsci::physics::astro::make_elem(common::SeriesQuantity<common::Length>::from_si(vec({-20000e3})),
                                     common::SeriesQuantity<common::Dimensionless>::from_si(vec({1.5})),
                                     common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0})),
                                     common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0})),
                                     common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0})),
                                     common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0})));
  try { (void)pluss::ma::natsci::physics::astro::period(open, mu); } catch (const pluss::Error &e) { out.writeln("period of a hyperbola: ", e.message()); }
  try { (void)pluss::ma::natsci::physics::astro::to_mean(vec({1.0}), vec({0.5})); } catch (const pluss::Error &e) { out.writeln("e = 1: ", e.message()); }
  try { (void)pluss::ma::natsci::physics::astro::to_mean(vec({-0.1}), vec({0.5})); } catch (const pluss::Error &e) { out.writeln("e < 0: ", e.message()); }
  try { (void)pluss::ma::natsci::physics::astro::to_mean(vec({0.5, 0.5}), vec({0.5})); } catch (const pluss::Error &e) { out.writeln("shapes: ", e.message()); }
  pluss::ma::natsci::physics::astro::KeplerOptions tight;
  tight.max_steps = 1;
  try { (void)pluss::ma::natsci::physics::astro::solve_mean(vec({0.999}), vec({0.001}), tight); } catch (const pluss::Error &e) { out.writeln("one step: ", e.message()); }
  tight.strict = false;
  const auto lax = pluss::ma::natsci::physics::astro::solve_mean(vec({0.999}), vec({0.001}), tight);
  out.writeln("with strict = false: converged = ", lax.converged.all().item<bool>() ? "yes" : "no", ", residual ", flat(lax.residual));
}
