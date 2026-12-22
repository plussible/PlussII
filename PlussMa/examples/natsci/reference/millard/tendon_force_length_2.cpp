#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({1.005, 1.02, 1.04, 1.06, 1.08});
  out.writeln("default   =", bz::value(ml::tendon_force_length(), x).items<double>());
  out.writeln("compliant =", bz::value(ml::tendon_force_length({.strain_at_one_force = 0.08}), x).items<double>());
}
