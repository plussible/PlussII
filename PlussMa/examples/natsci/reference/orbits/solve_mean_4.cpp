#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.sci(3));
  astro::KeplerOptions opt;
  opt.max_steps = 1;
  opt.check_every = 1;
  opt.strict = false;
  const auto bad = astro::solve_mean(pluss::make_series({0.99}), pluss::make_series({0.05}), opt);
  const auto good = astro::solve_mean(pluss::make_series({0.99}), pluss::make_series({0.05}));
  out.writeln("one step: converged =", flat(bad.converged.to(pluss::ScalarType::Float64)), " residual =", flat(bad.residual), "; default: converged =", flat(good.converged.to(pluss::ScalarType::Float64)), " residual =", flat(good.residual));
}
