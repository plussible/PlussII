#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // J0(i y) = I0(y) is real; J1(i y) = i I1(y) is imaginary.
  const auto y = pluss::make_series({0.5, 1.0, 3.0});
  const auto b = hemo::bessel_j01({y.mul(0.0), y});
  out.writeln("y         =", y.items<double>());
  out.writeln("I0(y)     =", b.j0.re.items<double>());
  out.writeln("|Im J0|   =", b.j0.im.abs().items<double>());
  out.writeln("I1(y)     =", b.j1.im.items<double>());
  out.writeln("|Re J1|   =", b.j1.re.abs().items<double>());
}
