#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace fluids = natsci::physics::fluids;
namespace les = fluids::les;

static constexpr double two_pi = 2.0 * std::numbers::pi;

static pluss::Series coordinate(const spatial::PeriodicGrid &grid, std::int64_t axis) {
  const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
  std::vector<std::int64_t> view(2, 1);
  view[static_cast<std::size_t>(axis)] = n;
  return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
}

// a deterministic stream function with modes up to wavenumber kmax in each direction: amplitudes fall as k^-slope, phases come from a small generator
static pluss::Series field(const pluss::Series &x, const pluss::Series &y, int kmax, double slope, bool want_u) {
  std::uint64_t seed = 12345;
  const auto next = [&seed] { seed = seed * 6364136223846793005ULL + 1442695040888963407ULL; return static_cast<double>(seed >> 11) / 9007199254740992.0; };
  auto total = x.mul(0.0);
  for (int kx = 0; kx <= kmax; ++kx)
    for (int ky = 1; ky <= kmax; ++ky) {
      const double k = std::sqrt(static_cast<double>(kx * kx + ky * ky)), phase = two_pi * next();
      const auto angle = x.mul(static_cast<double>(kx)).add(y.mul(static_cast<double>(ky))).add(phase);
      // u = d psi / d y, v = -d psi / d x for psi = k^-slope cos(angle)
      const double amplitude = std::pow(k, -slope);
      total = total.add((want_u ? angle.sin().mul(-static_cast<double>(ky)) : angle.sin().mul(static_cast<double>(kx))).mul(amplitude));
    }
  return total;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3).with_sep(""));
  const std::int64_t n = 32;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  out.writeln("a flow with modes up to wavenumber kmax: C_s^2 the dynamic model finds with and without the clip at zero, against the fixed 0.17^2 = 0.0289");
  for (int kmax : {1, 3, 6, 10}) {
    const auto u = field(x, y, kmax, 1.5, true), v = field(x, y, kmax, 1.5, false);
    const auto state = fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0)),
                                          common::SeriesQuantity<common::Pressure>::from_si(u.mul(0.0)), grid);
    les::Closure clipped, free;
    clipped.model = free.model = les::Model::DynamicSmagorinsky;
    free.clip = false;  // allow a negative C_s^2: energy flowing from the small scales back to the large ones (backscatter)
    les::Closure fixed;
    fixed.model = les::Model::Smagorinsky;
    // for a field-wide constant, nu_t = C_s^2 Delta^2 |S|, and the fixed model with C_s = 1 gives Delta^2 |S|, so the ratio of the means is C_s^2
    fixed.constant = 1.0;
    const double unit = les::eddy_viscosity(state, grid, fixed).si_value().mean().item<double>();
    out.writeln("kmax ", kmax, ": C_s^2 clipped ", les::eddy_viscosity(state, grid, clipped).si_value().mean().item<double>() / unit, ", unclipped ", les::eddy_viscosity(state, grid, free).si_value().mean().item<double>() / unit);
  }
}
