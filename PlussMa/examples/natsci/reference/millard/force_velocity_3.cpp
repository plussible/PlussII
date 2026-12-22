#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::force_velocity({.isometric_slope = 3.0, .concentric_curviness = 0.3});
  const auto v = pluss::series::linspace(-0.95, 0.95, 7, pluss::ScalarType::Float64);
  const auto f = bz::value(curve, v);
  out.writeln("increasing =", f.diff(1).gt(0.0).all().item<bool>());
  out.writeln("largest inverse error =", bz::inverse(curve, f).sub(v).abs().amax().item<double>());
}
