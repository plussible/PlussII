#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // the same constant-kernel problem on geometric grids x_k = ratio^k: coarser grids need far fewer bins
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64);
  const double t = 4.0;
  out.writeln("exact at t = 4: clusters ", 1.0 / (1.0 + t / 2.0), ", mass 1, second moment 1 + t = ", 1.0 + t);
  for (double ratio : {2.0, std::sqrt(2.0), std::pow(2.0, 0.25)}) {
    const std::int64_t bins = static_cast<std::int64_t>(std::round(15.0 * std::log(2.0) / std::log(ratio))) + 1;  // sizes 1 ... 2^15
    const auto grid = pb::geometric_grid(1.0, ratio, bins);
    const pluss::Series kernel = pluss::series::ones({bins, bins}, cfg);
    const auto op = pb::build_aggregation_operator(grid, kernel);
    std::vector<double> start(static_cast<std::size_t>(bins), 0.0);
    start[0] = 1.0;
    const auto rhs = [&](const pluss::Series &n) { return pb::aggregation_rhs(n, op, kernel); };
    const pluss::Series n = pb::ssprk3(rhs, pluss::make_series(start, {bins}).to(pluss::ScalarType::Float64), 0.0, t, 400);
    out.writeln("ratio ", ratio, " (", bins, " bins): clusters ", pb::pivot_moment(n, grid, 0).item<double>(), ", mass ", pb::pivot_moment(n, grid, 1).item<double>(), ", second moment ", pb::pivot_moment(n, grid, 2).item<double>());
  }
}
