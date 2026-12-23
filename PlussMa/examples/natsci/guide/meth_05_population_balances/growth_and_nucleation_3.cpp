#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // three crystallizers in ONE call: the leading axis is a lane, each lane has its own growth rate G = 0.5, 1, 2
  const std::int64_t bins = 200, lanes = 3;
  const auto grid = pb::uniform_grid(0.0, 20.0, bins);
  const std::vector<double> rates{0.5, 1.0, 2.0};
  std::vector<double> n0, growth;
  for (double rate : rates) {
    for (double c : grid.centers) n0.push_back(std::exp(-(c - 3.0) * (c - 3.0) / 0.5));
    for (std::int64_t i = 0; i <= bins; ++i) growth.push_back(rate);
  }
  const pluss::Series start = pluss::make_series(n0, {lanes, bins}).to(pluss::ScalarType::Float64);
  const pluss::Series g_edges = pluss::make_series(growth, {lanes, bins + 1}).to(pluss::ScalarType::Float64);
  const auto rhs = [&](const pluss::Series &n) { return pb::growth_rhs(n, grid, g_edges, 0.0); };
  const pluss::Series n = pb::ssprk3(rhs, start, 0.0, 4.0, 800);
  const pluss::Series number = pb::moment(n, grid, 0), length = pb::moment(n, grid, 1);
  const pluss::Series mean_size = length.div(number);
  for (std::int64_t k = 0; k < lanes; ++k)
    out.writeln("G = ", rates[static_cast<std::size_t>(k)], ": mean size ", mean_size.select(0, k).item<double>(), " (3 + G t = ", 3.0 + rates[static_cast<std::size_t>(k)] * 4.0, "), crystals ", number.select(0, k).item<double>());
}
