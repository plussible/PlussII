#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic line of n points over the length l, and a periodic plane of n0 x n1 points over l0 x l1
  const auto line = [](std::int64_t n, double l) { return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(l / static_cast<double>(n))}); };
  const auto plane = [](std::int64_t n0, std::int64_t n1, double l0, double l1) {
    return spatial::make_periodic_grid({n0, n1}, {ScalarQuantity<common::Length>::from_si(l0 / static_cast<double>(n0)), ScalarQuantity<common::Length>::from_si(l1 / static_cast<double>(n1))});
  };
  // the angle 2 pi j / n of the points of a line of n points
  const auto angle = [&](std::int64_t n) { return pluss::series::arange(0, n, 1, f64).mul(2.0 * std::numbers::pi / static_cast<double>(n)); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = line(32, 1.0);
  const auto x = angle(32);
  const auto batch = x.cos().unsqueeze(0).unite(std::vector<pluss::Series>{x.mul(2.0).cos().unsqueeze(0), x.mul(3.0).cos().unsqueeze(0)}, 0);
  const auto solved = spectral::solve(batch, grid, false);
  const auto value = spectral::symbol(grid, false, f64).value;
  out.writeln("shape =", solved.sizes());
  for (std::int64_t b = 0; b < 3; ++b)
    out.writeln("problem", b, " largest difference from rhs / eigenvalue =", flat(solved.select(0, b).sub(batch.select(0, b).div(flat(value.select(0, b + 1))[0])).abs().amax())[0]);
}
