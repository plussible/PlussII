#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::force_velocity();
  const auto v = pluss::make_series({-1.0, -0.5, 0.0, 0.5, 1.0});
  out.writeln("velocity =", v.items<double>());
  out.writeln("force    =", bz::value(curve, v).items<double>());
  out.writeln("slope at 0 =", bz::evaluate(curve, pluss::make_series({0.0})).slope.items<double>());
}
