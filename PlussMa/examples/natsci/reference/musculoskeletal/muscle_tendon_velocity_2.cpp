#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const ms::Moments moments{.coefficients = pluss::make_series({0.03, 0.04, -0.04}).reshape({1, 1, 3}), .reference_length = pluss::make_series({0.3}), .reference_angle = pluss::make_series({0.0})};
  const double t = 0.7, h = 1e-5;
  const auto q = [&](double s) { return pluss::make_series({0.5 + 0.8 * std::sin(s)}); };
  const auto qd = pluss::make_series({0.8 * std::cos(t)});
  const auto analytic = ms::muscle_tendon_velocity(moments, q(t), qd);
  const auto numeric = ms::muscle_tendon_length(moments, q(t + h)).sub(ms::muscle_tendon_length(moments, q(t - h))).div(2.0 * h);
  out.writeln("difference =", analytic.sub(numeric).abs().items<double>());
}
