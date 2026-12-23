#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

static pluss::Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a continuous crystallizer: new crystals of size 0 are born at rate B0 = 2 per unit time, all grow at G = 1,
  // and crystals leave through the upper end of the size range L = 10
  const double b0 = 2.0, g = 1.0;
  const std::int64_t bins = 200;
  const auto grid = pb::uniform_grid(0.0, 10.0, bins);
  const pluss::Series growth = vec(std::vector<double>(bins + 1, g));
  const auto rhs = [&](const pluss::Series &n) { return pb::growth_rhs(n, grid, growth, b0); };
  const pluss::Series empty = vec(std::vector<double>(bins, 0.0));
  for (double t : {3.0, 6.0, 15.0}) {
    const pluss::Series n = pb::ssprk3(rhs, empty, 0.0, t, static_cast<std::int64_t>(t * 100));
    out.writeln("t = ", t, ": crystals ", pb::moment(n, grid, 0).item<double>(), ", total length ", pb::moment(n, grid, 1).item<double>(),
                ", density at L = 5: ", n.select(0, bins / 2).item<double>());
  }
  out.writeln("before outflow: B0 t = ", b0 * 3.0, " crystals and B0 G t^2 / 2 = ", b0 * g * 9.0 / 2.0, " total length at t = 3");
  out.writeln("steady state: density B0 / G = ", b0 / g, " and ", b0 / g * 10.0, " crystals in the range");
}
