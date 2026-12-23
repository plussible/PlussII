#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

static pluss::Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // crystals of size L with a Gaussian size distribution centred at 3 and every crystal growing at G = 1:
  // the distribution slides to the right, n(L, t) = n0(L - G t)
  double previous = 0.0;
  for (std::int64_t bins : {100, 200, 400}) {
    const auto grid = pb::uniform_grid(0.0, 10.0, bins);
    const auto centers = vec(grid.centers);
    const auto n0 = centers.sub(3.0).square().neg().div(0.5).exp();
    const auto exact = centers.sub(5.0).square().neg().div(0.5).exp();  // after t = 2
    const pluss::Series growth = vec(std::vector<double>(static_cast<std::size_t>(bins) + 1, 1.0));  // G at the bins + 1 cell edges
    const auto rhs = [&](const pluss::Series &n) { return pb::growth_rhs(n, grid, growth, 0.0); };
    const pluss::Series n = pb::ssprk3(rhs, n0, 0.0, 2.0, bins * 2);
    const double error = std::sqrt(n.sub(exact).square().sum().item<double>() * grid.width(0));
    out.writeln(bins, " bins: L2 error = ", error, previous > 0.0 ? "   (previous / this = " : "", previous > 0.0 ? std::to_string(previous / error) + ")" : "");
    out.writeln("        number: ", pb::moment(n, grid, 0).item<double>(), " (start ", pb::moment(n0, grid, 0).item<double>(), ")");
    previous = error;
  }
}
