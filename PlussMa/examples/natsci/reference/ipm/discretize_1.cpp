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
  out.writeln("shape =", a.sizes());
  out.writeln("column sums at the centre of the mesh =", a.sum(-2, false).slice(0, 195, 200, 1).items<double>());
}
