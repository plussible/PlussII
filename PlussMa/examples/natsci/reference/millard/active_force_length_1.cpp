#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::active_force_length();
  const auto x = pluss::make_series({0.4441, 0.73, 1.0, 1.8123});
  out.writeln("length =", x.items<double>());
  out.writeln("value  =", bz::value(curve, x).items<double>());
}
