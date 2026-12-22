#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({1.0, 1.2, 1.4, 1.5, 1.7});
  out.writeln("default =", bz::value(ml::passive_force_length(), x).items<double>());
  out.writeln("stiffer =", bz::value(ml::passive_force_length({.strain_at_one_force = 0.5}), x).items<double>());
}
