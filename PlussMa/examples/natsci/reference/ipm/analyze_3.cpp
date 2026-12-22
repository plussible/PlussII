#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 300);
  const auto survival = pluss::make_series({0.9, 1.0, 1.3}).reshape({3, 1, 1});
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(survival);
  };
  const auto an = ipm::analyze(ipm::discretize(kernel, mesh), mesh.h);
  out.writeln("lambda =", an.lambda.items<double>());
  out.writeln("shape of w =", an.w.sizes());
}
