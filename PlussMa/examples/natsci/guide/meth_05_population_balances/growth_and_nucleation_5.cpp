#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

static pluss::Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // growth G = 1 on 100 bins of width 0.1 over a time span of 2: the Courant number is G dt / dh
  const std::int64_t bins = 100;
  const auto grid = pb::uniform_grid(0.0, 10.0, bins);
  std::vector<double> n0;
  for (double c : grid.centers) n0.push_back(std::exp(-(c - 3.0) * (c - 3.0) / 0.5));
  const pluss::Series g = vec(std::vector<double>(bins + 1, 1.0));
  const auto rhs = [&](const pluss::Series &n) { return pb::growth_rhs(n, grid, g, 0.0); };
  for (std::int64_t steps : {4, 20, 200}) {
    const double dt = 2.0 / static_cast<double>(steps);
    const pluss::Series n = pb::ssprk3(rhs, vec(n0), 0.0, 2.0, steps);
    out.writeln(steps, " steps: Courant number ", dt / grid.width(0), ", density range [", n.min().item<double>(), ", ", n.max().item<double>(), "]");
  }
}
