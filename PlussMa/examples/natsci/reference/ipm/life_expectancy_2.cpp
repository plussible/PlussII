#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mesh = ipm::mesh(0.0, 10.0, 200);
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    const auto survival = z.sub(5.0).mul(0.6).sigmoid().mul(0.95);
    return ipm::gaussian_density(zprime, z.mul(0.9).add(0.8), pluss::make_series({0.5})).mul(survival);
  };
  const auto eta = ipm::life_expectancy(ipm::discretize(kernel, mesh));
  out.writeln("sizes     =", mesh.nodes.slice(0, 9, 200, 40).items<double>());
  out.writeln("lifetimes =", eta.slice(0, 9, 200, 40).items<double>());
}
