#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // growth kernel: constant survival c, next size ~ Normal(1 + 0.5 z, 1)
  const double c = 1.3;
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(c);
  };
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto an = ipm::analyze(ipm::discretize(kernel, mesh), mesh.h);
  out.writeln("lambda =", an.lambda.item<double>(), " exact", c);
  out.writeln("v at the middle node =", an.v.select(0, 200).item<double>(), " exact 1");
  const auto stationary = ipm::gaussian_density(mesh.nodes, pluss::make_series({2.0}), pluss::make_series({std::sqrt(1.0 / 0.75)}));
  out.writeln("largest difference of w from the stationary density =", an.w.sub(stationary).abs().amax().item<double>());
  out.writeln("converged =", an.converged);
}
