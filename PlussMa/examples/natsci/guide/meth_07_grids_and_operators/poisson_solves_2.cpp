#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace spatial = common::spatial;

static pluss::Series coordinate(const spatial::PeriodicGrid &grid, std::int64_t axis) {
  const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
  std::vector<std::int64_t> view(grid.shape().size(), 1);
  view[static_cast<std::size_t>(axis)] = n;
  return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
}
// a reproducible irregular right-hand side: a fixed linear congruential sequence with its mean removed
static pluss::Series noise(std::int64_t n) {
  std::vector<double> v(static_cast<std::size_t>(n * n));
  std::uint64_t state = 12345;
  for (double &e : v) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    e = static_cast<double>(state >> 11) / 9007199254740992.0 - 0.5;
  }
  const pluss::Series s = pluss::make_series(v, {n, n}).to(pluss::ScalarType::Float64);
  return s.sub(s.mean());
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2).with_sep(""));
  const double two_pi = 2.0 * std::numbers::pi;
  for (std::int64_t n : {32, 64, 128}) {
    const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
    const pluss::Series rhs = noise(n);
    spatial::PoissonOptions spectral, cg, multigrid;
    spectral.method = spatial::PoissonMethod::Fft;
    cg.method = spatial::PoissonMethod::ConjugateGradient;
    multigrid.method = spatial::PoissonMethod::Multigrid;
    cg.solve.relative_tolerance = multigrid.solve.relative_tolerance = 1e-10;
    cg.solve.max_iterations = 5000;
    const auto a = spatial::solve_poisson(rhs, grid, spectral);
    const auto b = spatial::solve_poisson(rhs, grid, cg);
    const auto c = spatial::solve_poisson(rhs, grid, multigrid);
    out.writeln(n, " x ", n, ": Fft ", a.iterations, " iterations | conjugate gradient ", b.iterations, " iterations, differs from Fft by ", b.solution.sub(a.solution).abs().max().item<double>(),
                " | multigrid ", c.iterations, " iterations, differs by ", c.solution.sub(a.solution).abs().max().item<double>());
  }
}
