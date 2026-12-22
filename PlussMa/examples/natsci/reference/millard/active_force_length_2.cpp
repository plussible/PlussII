#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({0.3, 0.6, 1.0, 1.4, 1.7, 2.5});
  out.writeln("length  =", x.items<double>());
  out.writeln("default =", bz::value(ml::active_force_length(), x).items<double>());
  out.writeln("narrow  =", bz::value(ml::active_force_length({.min_length = 0.6, .max_length = 1.5}), x).items<double>());
}
