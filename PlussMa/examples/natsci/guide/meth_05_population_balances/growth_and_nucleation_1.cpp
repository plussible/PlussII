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
    std::vector<double> n0, exact;
    for (double c : grid.centers) {
      n0.push_back(std::exp(-(c - 3.0) * (c - 3.0) / 0.5));
      exact.push_back(std::exp(-(c - 5.0) * (c - 5.0) / 0.5));  // after t = 2
    }
    const pluss::Series growth = vec(std::vector<double>(static_cast<std::size_t>(bins) + 1, 1.0));  // G at the bins + 1 cell edges
    const auto rhs = [&](const pluss::Series &n) { return pb::growth_rhs(n, grid, growth, 0.0); };
    const pluss::Series n = pb::ssprk3(rhs, vec(n0), 0.0, 2.0, bins * 2);
    double error = 0.0;
    const auto host = n.host<double>();
    for (std::size_t i = 0; i < host.size(); ++i) error += (host[i] - exact[i]) * (host[i] - exact[i]) * grid.width(0);
    error = std::sqrt(error);
    out.writeln(bins, " bins: L2 error = ", error, previous > 0.0 ? "   (previous / this = " : "", previous > 0.0 ? std::to_string(previous / error) + ")" : "");
    out.writeln("        number: ", pb::moment(n, grid, 0).item<double>(), " (start ", pb::moment(vec(n0), grid, 0).item<double>(), ")");
    previous = error;
  }
}
