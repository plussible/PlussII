#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const ms::Moments moments{.coefficients = pluss::make_series({0.03, 0.04, -0.04}).reshape({1, 1, 3}), .reference_length = pluss::make_series({0.3}), .reference_angle = pluss::make_series({0.0})};
  const auto q = pluss::make_series({0.0, 0.25, 0.5, 0.75, 1.0}).unsqueeze(-1);
  out.writeln("angle =", q.squeeze(-1).items<double>());
  out.writeln("arm   =", ms::moment_arms(moments, q).reshape({5}).items<double>());
}
