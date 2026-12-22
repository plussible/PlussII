#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const ms::Moments moments{.coefficients = pluss::make_series({0.04, 0.03}).reshape({1, 2, 1}), .reference_length = pluss::make_series({0.5}), .reference_angle = pluss::make_series({0.0, 0.0})};
  out.writeln("length =", ms::muscle_tendon_length(moments, pluss::make_series({0.5, 1.0})).items<double>(), " expected", 0.5 - 0.04 * 0.5 - 0.03 * 1.0);
}
