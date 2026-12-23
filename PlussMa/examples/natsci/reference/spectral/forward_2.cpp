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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto grid = line(16, 1.0);
  const auto u = angle(16).mul(2.0).sin().add(1.5);
  const auto spectrum = spectral::forward(u, grid).abs();
  out.writeln("frequency 0 =", flat(spectrum.select(0, 0))[0], " sum of the field =", flat(u.sum())[0]);
  out.writeln("frequency 2 =", flat(spectrum.select(0, 2))[0]);
  out.writeln("largest of the other frequencies =", flat(spectrum.select(0, 1).maximum(spectrum.select(0, 3)).maximum(spectrum.select(0, 4)))[0]);
}
