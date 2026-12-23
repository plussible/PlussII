#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // clusters of k monomers on the integer grid 1, 2, ..., 200; any two clusters merge at the same rate (kernel K = 1)
  const std::int64_t bins = 200;
  const auto grid = pb::integer_grid(bins);
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64);
  const pluss::Series kernel = pluss::series::ones({bins, bins}, cfg);
  const auto op = pb::build_aggregation_operator(grid, kernel);
  std::vector<double> start(bins, 0.0);
  start[0] = 1.0;  // one unit of monomers per volume
  const pluss::Series n0 = pluss::make_series(start, {bins}).to(pluss::ScalarType::Float64);
  const auto rhs = [&](const pluss::Series &n) { return pb::aggregation_rhs(n, op, kernel); };
  const double t = 4.0;
  const pluss::Series n = pb::ssprk3(rhs, n0, 0.0, t, 400);
  const double tau = t / 2.0;
  out.writeln("cluster size k : simulated  exact (t/2)^(k-1) / (1 + t/2)^(k+1)");
  for (std::int64_t k = 1; k <= 5; ++k)
    out.writeln("  k = ", k, " : ", n.select(0, k - 1).item<double>(), "    ", std::pow(tau, k - 1) / std::pow(1.0 + tau, k + 1));
  out.writeln("clusters in total: ", pb::pivot_moment(n, grid, 0).item<double>(), "   exact 1 / (1 + t/2) = ", 1.0 / (1.0 + tau));
  out.writeln("monomers in total: ", pb::pivot_moment(n, grid, 1).item<double>(), "   (start 1)");
}
