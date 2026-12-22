#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto mu = pluss::make_series({1.5, 0.004}), alpha = pluss::make_series({1.3, 5.0});
  const auto lambda = pluss::make_series({1.1, 1.2, 1.3, 1.4, 1.5, 1.6}).reshape({2, 3});
  out.writeln("shape =", tis::ogden_uniaxial(lambda, mu, alpha).sizes());
  const double mu0 = 0.5 * mu.mul(alpha).sum().item<double>();
  out.writeln("slope near 1 =", tis::ogden_uniaxial(pluss::make_series({1.0001}), mu, alpha).items<double>()[0] / 1e-4, " 3 mu0 =", 3.0 * mu0);
}
