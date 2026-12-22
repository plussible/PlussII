#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const ms::Moments moments{.coefficients = pluss::make_series({0.04, 0.0,   0.03, 0.02}).reshape({2, 2, 1}), .reference_length = pluss::make_series({0.3, 0.4}), .reference_angle = pluss::make_series({0.0, 0.0})};
  const auto r = ms::moment_arms(moments, pluss::make_series({0.6, 1.2}));
  out.writeln("shape =", r.sizes());
  out.writeln("muscle 0 =", r.select(0, 0).items<double>(), " muscle 1 =", r.select(0, 1).items<double>());
}
