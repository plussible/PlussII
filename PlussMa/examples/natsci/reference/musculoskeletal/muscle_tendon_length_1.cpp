#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const ms::Moments moments{.coefficients = pluss::make_series({0.03, 0.04, -0.04}).reshape({1, 1, 3}), .reference_length = pluss::make_series({0.3}), .reference_angle = pluss::make_series({0.0})};
  const auto q = pluss::make_series({0.4, 0.8, 1.2});
  out.writeln("length   =", ms::muscle_tendon_length(moments, q.unsqueeze(-1)).reshape({3}).items<double>());
  out.writeln("closed   =", q.mul(0.03).add(q.square().mul(0.02)).sub(q.pow(3.0).mul(0.04 / 3.0)).neg().add(0.3).items<double>());
}
