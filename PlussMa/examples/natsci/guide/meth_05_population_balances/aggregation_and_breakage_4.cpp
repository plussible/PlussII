#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace pb = pluss::ma::natsci::common::population_balance;

static pluss::Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a monodisperse start on the geometric grid 1, 2, 4, 8, 16: one particle of size 1, stored as a COUNT per pivot bin
  const auto grid = pb::geometric_grid(1.0, 2.0, 5);
  std::vector<double> counts(5, 0.0);
  counts[0] = 1.0;
  const pluss::Series n = vec(counts);
  out.writeln("pivot_moment(counts, 1) = ", pb::pivot_moment(n, grid, 1).item<double>(), "   <- the mass: one particle of size 1");
  out.writeln("moment(counts, 1)       = ", pb::moment(n, grid, 1).item<double>(), "   <- reads the count as a density and multiplies by the bin width");
}
