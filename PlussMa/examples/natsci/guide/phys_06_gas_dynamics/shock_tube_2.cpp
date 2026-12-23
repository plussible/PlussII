#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace gas = natsci::physics::fluids::gas;

static common::ScalarQuantity<common::Length> metres(double v) { return common::ScalarQuantity<common::Length>::from_si(v); }
static common::ScalarQuantity<common::Time> seconds(double v) { return common::ScalarQuantity<common::Time>::from_si(v); }

static gas::State sod_state(const spatial::BoxGrid &grid, std::int64_t n) {
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(n));
  const auto left = x.lt(0.5);
  const auto rho = pluss::series::where(left, pluss::series::full_like(x, 1.0), pluss::series::full_like(x, 0.125));
  const auto p = pluss::series::where(left, pluss::series::full_like(x, 1.0), pluss::series::full_like(x, 0.1));
  return gas::make(common::SeriesQuantity<gas::Density>::from_si(rho),
                   common::SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({1, n}, pluss::ScalarType::Float64)),
                   common::SeriesQuantity<gas::EnergyDensity>::from_si(p.div(0.4)), grid);
}

// the exact density of the Sod problem at time t: find the star pressure p* from  fL(p) + fR(p) = 0, then read off the waves
static double exact_density(double x, double t) {
  const double g = 1.4, rl = 1.0, pl = 1.0, rr = 0.125, pr = 0.1;
  const double cl = std::sqrt(g * pl / rl), cr = std::sqrt(g * pr / rr);
  const auto f = [&](double p, double rk, double pk, double ck) {
    if (p > pk) return (p - pk) * std::sqrt((2.0 / ((g + 1.0) * rk)) / (p + (g - 1.0) / (g + 1.0) * pk));  // shock
    return 2.0 * ck / (g - 1.0) * (std::pow(p / pk, (g - 1.0) / (2.0 * g)) - 1.0);                        // rarefaction
  };
  double ps = 0.3;
  for (int i = 0; i < 60; ++i) {  // Newton with a numerical derivative: the residual is smooth and monotone in p
    const double h = 1e-7, r = f(ps, rl, pl, cl) + f(ps, rr, pr, cr);
    ps -= r / ((f(ps + h, rl, pl, cl) + f(ps + h, rr, pr, cr) - r) / h);
  }
  const double us = 0.5 * (f(ps, rr, pr, cr) - f(ps, rl, pl, cl));
  const double rsl = rl * std::pow(ps / pl, 1.0 / g), csl = std::sqrt(g * ps / rsl);
  const double rsr = rr * ((ps / pr + (g - 1.0) / (g + 1.0)) / ((g - 1.0) / (g + 1.0) * ps / pr + 1.0));
  const double shock = (x - 0.5) / t, shock_speed = us * rsr / (rsr - rr);
  if (shock < -cl) return rl;
  if (shock < us - csl) {  // inside the fan
    const double u = 2.0 / (g + 1.0) * (cl + shock), c = cl - 0.5 * (g - 1.0) * u;
    return rl * std::pow(c / cl, 2.0 / (g - 1.0));
  }
  if (shock < us) return rsl;
  if (shock < shock_speed) return rsr;
  return rr;
}

// the L1 error of the density at time 0.2, and the smallest density the run ever produced
static std::pair<double, double> run(std::int64_t n, gas::FluxScheme flux, gas::Recon recon) {
  const auto grid = spatial::make_box_grid({n}, {metres(1.0 / n)});
  const auto rules = gas::bounds(grid, {gas::slip({0, spatial::Side::Low}), gas::slip({0, spatial::Side::High})});
  gas::RunOptions run;
  run.step.rule = gas::Rule::Rk3;
  run.step.recon = recon;
  run.step.flux = flux;
  const auto path = gas::evolve_to(sod_state(grid, n), grid, rules, seconds(0.0), seconds(0.2), {}, run);
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, -1);
  double error = 0.0;
  for (std::int64_t i = 0; i < n; ++i) error += std::abs(rho.select(0, i).item<double>() - exact_density((static_cast<double>(i) + 0.5) / n, 0.2)) / n;
  return {error, rho.min().item<double>()};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  out.writeln("how the flux and the reconstruction change the answer (200 cells)");
  const struct { const char *name; gas::FluxScheme flux; gas::Recon recon; } schemes[] = {
      {"Rusanov, piecewise constant", gas::FluxScheme::Rusanov, gas::Recon::Cell},
      {"Rusanov, minmod", gas::FluxScheme::Rusanov, gas::Recon::Minmod},
      {"HLLC, minmod", gas::FluxScheme::Hllc, gas::Recon::Minmod},
      {"HLLC, van Leer", gas::FluxScheme::Hllc, gas::Recon::VanLeer},
      {"HLLC, WENO5", gas::FluxScheme::Hllc, gas::Recon::Weno5},
      {"Roe, MC", gas::FluxScheme::Roe, gas::Recon::Mc}};
  for (const auto &s : schemes) {
    const auto r = run(200, s.flux, s.recon);
    out.writeln(s.name, ": L1 density error ", r.first, ", smallest density ", r.second);
  }
}
