#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // every particle of size y splits at rate S = 1 into two fragments whose sizes are uniform on (0, y): beta(x, y) = 2 / y
  // one particle of size 1 starts the run; the grid reaches down to the "floor" size
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64);
  out.writeln("exact at t = 1: particles e = ", std::exp(1.0), ", mass 1");
  for (double floor_size : {1.0 / 16.0, 1.0 / 256.0, 1.0 / 4096.0}) {
    const std::int64_t bins = static_cast<std::int64_t>(std::round(-std::log2(floor_size) * 2.0)) + 1;  // ratio sqrt 2, pivots floor ... 1
    const auto grid = pb::geometric_grid(floor_size, std::sqrt(2.0), bins);
    const auto op = pb::build_breakage_operator(grid, [](double, double y) { return 2.0 / y; }, pluss::series::zeros({1}, cfg));
    const pluss::Series selection = pluss::series::ones({bins}, cfg);
    std::vector<double> start(static_cast<std::size_t>(bins), 0.0);
    start.back() = 1.0;
    const auto rhs = [&](const pluss::Series &n) { return pb::breakage_rhs(n, op, selection); };
    const pluss::Series n = pb::ssprk3(rhs, pluss::make_series(start, {bins}).to(pluss::ScalarType::Float64), 0.0, 1.0, 400);
    out.writeln("floor 1/", std::llround(1.0 / floor_size), " (", bins, " bins): particles ", pb::pivot_moment(n, grid, 0).item<double>(), ", mass ", pb::pivot_moment(n, grid, 1).item<double>());
  }
}
