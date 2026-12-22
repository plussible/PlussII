#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto map = [](const pluss::Series &x, const pluss::Series &r) { return maps::logistic(x, r); };
  std::vector<double> r = {2.0, maps::superstable_parameter(map, 0.5, 2, pluss::make_series({3.2})).items<double>()[0]};
  for (int n = 2; n <= 6; ++n) {
    const double guess = r[n - 1] + (r[n - 1] - r[n - 2]) / 4.669;
    r.push_back(maps::superstable_parameter(map, 0.5, std::int64_t{1} << n, pluss::make_series({guess})).items<double>()[0]);
  }
  const auto rs = pluss::make_series(r);
  const auto gaps = rs.slice(0, 1, 7, 1).sub(rs.slice(0, 0, 6, 1));
  out.writeln("R_n    =", rs.items<double>());
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("ratios =", gaps.slice(0, 0, 5, 1).div(gaps.slice(0, 1, 6, 1)).items<double>());
}
