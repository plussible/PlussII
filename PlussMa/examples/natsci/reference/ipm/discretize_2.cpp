#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 200);
  const auto slope = pluss::make_series({0.3, 0.5, 0.7}).reshape({3, 1, 1});
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(slope).add(1.0), pluss::make_series({1.0}));
  };
  const auto a = ipm::discretize(kernel, mesh);
  out.writeln("shape =", a.sizes());
  out.writeln("mass at the middle node, per kernel =", a.select(2, 100).sum(-1, false).items<double>());
}
