#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::passive_force_length({.strain_at_zero_force = 0.1, .strain_at_one_force = 0.7, .stiffness_at_one_force = 3.5});
  const auto x = pluss::make_series({1.0, 1.1, 1.3, 1.7});
  out.writeln("length =", x.items<double>());
  out.writeln("force  =", bz::value(curve, x).items<double>());
  out.writeln("slope at unit force =", bz::evaluate(curve, pluss::make_series({1.7})).slope.items<double>());
}
