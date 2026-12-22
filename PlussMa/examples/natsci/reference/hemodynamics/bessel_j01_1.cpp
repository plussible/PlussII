#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto x = pluss::make_series({0.0, 1.0, 2.404825557695773});
  const auto b = hemo::bessel_j01({x, x.mul(0.0)});
  out.writeln("x  =", x.items<double>());
  out.writeln("J0 =", b.j0.re.abs().items<double>());
  out.writeln("J1 =", b.j1.re.items<double>());
}
