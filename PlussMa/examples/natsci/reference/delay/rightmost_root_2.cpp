#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // Three lanes at once. A negative real part means the equilibrium is stable; each root is checked against the characteristic equation.
  const auto a = pluss::make_series({0.0, 0.0, 1.0});
  const auto b = pluss::make_series({1.0, 2.0, 2.0});
  const auto tau = pluss::make_series({1.0, 1.0, 0.5});
  const auto root = delay::rightmost_root(a, b, tau);
  const auto lambda = pluss::series::complex(root.re, root.im);
  const auto residual = lambda.add(a).add(lambda.mul(tau).neg().exp().mul(b)).abs();
  out.writeln("Re lambda =", root.re.items<double>());
  out.writeln("Im lambda =", root.im.items<double>());
  out.writeln("stable    =", root.re.lt(0.0).items<bool>());
  out.writeln("residual  =", residual.items<double>());
}
