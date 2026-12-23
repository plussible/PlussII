#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

static pluss::Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  const std::int64_t bins = 100;
  const auto grid = pb::uniform_grid(0.0, 10.0, bins);
  std::vector<double> n0;
  for (double c : grid.centers) n0.push_back(std::exp(-(c - 3.0) * (c - 3.0) / 0.5));
  try {  // growth rates given at the 100 bin centres instead of the 101 bin edges
    pb::growth_rhs(vec(n0), grid, vec(std::vector<double>(bins, 1.0)), 0.0);
  } catch (const pluss::Error &e) { out.writeln("growth at centres: ", e.message()); }
  try {  // a negative nucleation rate
    pb::growth_rhs(vec(n0), grid, vec(std::vector<double>(bins + 1, 1.0)), -1.0);
  } catch (const pluss::Error &e) { out.writeln("negative nucleation: ", e.message()); }
  try {  // an upper size below the lower one
    pb::uniform_grid(5.0, 1.0, 10);
  } catch (const pluss::Error &e) { out.writeln("reversed grid: ", e.message()); }
  try {  // a NaN in the starting density travels through every step and is reported when the run ends
    std::vector<double> bad = n0;
    bad[10] = std::nan("");
    const pluss::Series g = vec(std::vector<double>(bins + 1, 1.0));
    pb::ssprk3([&](const pluss::Series &n) { return pb::growth_rhs(n, grid, g, 0.0); }, vec(bad), 0.0, 1.0, 100);
  } catch (const pluss::Error &e) { out.writeln("NaN density: ", e.message()); }
}
