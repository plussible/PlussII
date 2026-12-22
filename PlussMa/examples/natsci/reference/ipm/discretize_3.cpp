#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // growth kernel: constant survival c, next size ~ Normal(1 + 0.5 z, 1)
  const double c = 1.3;
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(c);
  };
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto a = ipm::discretize(kernel, mesh);
  const auto n0 = ipm::gaussian_density(mesh.nodes, pluss::make_series({2.0}), pluss::make_series({0.05}));
  const auto n1 = a.matmul(n0.unsqueeze(-1)).squeeze(-1);
  const auto exact = ipm::gaussian_density(mesh.nodes, pluss::make_series({2.0}), pluss::make_series({std::sqrt(1.0 + 0.25 * 0.0025)})).mul(c);
  out.writeln("largest difference from the exact image =", n1.sub(exact).abs().amax().item<double>());
}
