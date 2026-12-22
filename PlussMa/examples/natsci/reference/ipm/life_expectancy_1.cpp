#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(0.8);
  };
  const auto eta = ipm::life_expectancy(ipm::discretize(kernel, mesh));
  out.writeln("at the middle of the mesh =", eta.slice(0, 198, 202, 1).items<double>());
  out.writeln("exact 1 / (1 - s) =", 1.0 / (1.0 - 0.8));
  out.writeln("at the lower edge =", eta.select(0, 0).item<double>());
}
