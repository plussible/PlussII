#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto v = pluss::make_series({-0.8, -0.3, 0.0, 0.4, 1.0});
  out.writeln("velocity =", v.items<double>());
  out.writeln("default  =", bz::value(ml::force_velocity(), v).items<double>());
  out.writeln("stronger =", bz::value(ml::force_velocity({.max_eccentric_multiplier = 1.8}), v).items<double>());
}
