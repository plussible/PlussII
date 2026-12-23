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
  const auto n0 = vec(grid.centers).sub(3.0).square().neg().div(0.5).exp();
  try {  // growth rates given at the 100 bin centres instead of the 101 bin edges
    pb::growth_rhs(n0, grid, vec(std::vector<double>(bins, 1.0)), 0.0);
  } catch (const pluss::Error &e) { out.writeln("growth at centres: ", e.message()); }
  try {  // a negative nucleation rate
    pb::growth_rhs(n0, grid, vec(std::vector<double>(bins + 1, 1.0)), -1.0);
  } catch (const pluss::Error &e) { out.writeln("negative nucleation: ", e.message()); }
  try {  // an upper size below the lower one
    pb::uniform_grid(5.0, 1.0, 10);
  } catch (const pluss::Error &e) { out.writeln("reversed grid: ", e.message()); }
  try {  // a NaN in the starting density travels through every step and is reported when the run ends
    const auto bad = pluss::series::where(pluss::series::arange(0, bins, 1, pluss::ScalarType::Float64).eq(10.0), n0.mul(0.0).add(std::nan("")), n0);
    const pluss::Series g = vec(std::vector<double>(bins + 1, 1.0));
    pb::ssprk3([&](const pluss::Series &n) { return pb::growth_rhs(n, grid, g, 0.0); }, bad, 0.0, 1.0, 100);
  } catch (const pluss::Error &e) { out.writeln("NaN density: ", e.message()); }
}
