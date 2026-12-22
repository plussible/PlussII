#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::tendon_force_length();
  const auto x = pluss::make_series({0.98, 1.002, 1.02, 1.035, 1.049, 1.07});
  out.writeln("length =", x.items<double>());
  out.writeln("force  =", bz::value(curve, x).items<double>());
  out.writeln("slope at unit force =", bz::evaluate(curve, pluss::make_series({1.049})).slope.items<double>(), " expected", 1.375 / 0.049);
}
