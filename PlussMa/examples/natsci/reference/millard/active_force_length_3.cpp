#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({0.6, 0.85, 1.2, 1.6});
  const double h = 1e-5;
  const auto smooth = ml::active_force_length();
  const auto numeric = bz::value(smooth, x.add(h)).sub(bz::value(smooth, x.sub(h))).div(2.0 * h);
  out.writeln("slope difference from central difference =", bz::evaluate(smooth, x).slope.sub(numeric).abs().items<double>());
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto near = pluss::make_series({0.70, 0.73, 0.76});
  out.writeln("curviness 1 =", bz::value(smooth, near).items<double>());
  out.writeln("curviness 0 =", bz::value(ml::active_force_length({.curviness = 0.0}), near).items<double>());
}
