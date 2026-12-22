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
  const auto a = ipm::discretize(kernel, mesh);
  const auto an = ipm::analyze(a, mesh.h);
  out.writeln("h sum w       =", an.w.sum().item<double>() * mesh.h);
  out.writeln("h sum v w     =", an.v.mul(an.w).sum().item<double>() * mesh.h);
  out.writeln("sum elasticity * h^2 =", an.elasticity.sum().item<double>() * mesh.h * mesh.h);
  out.writeln("shapes =", an.sensitivity.sizes(), an.elasticity.sizes());
}
