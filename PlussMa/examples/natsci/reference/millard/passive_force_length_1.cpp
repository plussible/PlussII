#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::passive_force_length();
  const auto x = pluss::make_series({0.9, 1.0, 1.35, 1.7, 1.9});
  out.writeln("length =", x);
  out.writeln("force  =", bz::value(curve, x));
  out.writeln("slope at unit force =", bz::evaluate(curve, pluss::make_series({1.7})).slope, " expected", 2.0 / 0.7);
}
