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
  const std::int64_t n = 64;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const pluss::Series rhs = noise(n);

  spatial::PoissonOptions few;
  few.method = spatial::PoissonMethod::ConjugateGradient;
  few.solve.max_iterations = 2;
  try { spatial::solve_poisson(rhs, grid, few); } catch (const pluss::Error &e) { out.writeln("two iterations allowed: ", e.message()); }
  few.require_convergence = false;
  const auto r = spatial::solve_poisson(rhs, grid, few);
  out.writeln("with require_convergence = false: converged = ", r.converged.all().item<bool>() ? "yes" : "no", ", relative residual ", r.relative_residual.max().item<double>(), " after ", r.iterations, " iterations");
}
