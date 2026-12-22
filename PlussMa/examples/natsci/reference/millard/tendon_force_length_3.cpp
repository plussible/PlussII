#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  namespace bz = pluss::subsp::math::bezier;
  const auto f = pluss::make_series({0.0, 0.2, 0.5, 1.0, 1.5});
  out.writeln("force          =", f.items<double>());
  out.writeln("length default =", bz::inverse(ml::tendon_force_length(), f).items<double>());
  out.writeln("length longer toe =", bz::inverse(ml::tendon_force_length({.force_at_toe_end = 0.9}), f).items<double>());
}
