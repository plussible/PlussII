#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mesh = ipm::mesh(-6.0, 10.0, 200);
  const auto survival = pluss::make_series({0.5, 0.8}).reshape({2, 1, 1});
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(survival);
  };
  const auto eta = ipm::life_expectancy(ipm::discretize(kernel, mesh));
  out.writeln("shape =", eta.sizes());
  out.writeln("at the middle: ", eta.select(1, 100).items<double>(), " exact 2, 5");
}
