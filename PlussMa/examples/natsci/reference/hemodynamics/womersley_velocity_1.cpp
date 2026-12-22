#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(5));
  const double alpha = 0.1, rho = 1.0, omega = 1.0, a = 1.0;
  const auto s = pluss::make_series({0.0, 0.5, 0.9, 1.0});
  const auto ones = s.mul(0.0).add(1.0);
  const auto u = hemo::womersley_velocity(s, ones.mul(alpha), ones.mul(omega), rho, ones.mul(a));
  out.writeln("s         =", s.items<double>());
  out.writeln("Re u      =", u.re.items<double>());
  out.writeln("Im u      =", u.im.items<double>());
  out.writeln("parabola  =", s.square().neg().add(1.0).mul(a * alpha * alpha / (4.0 * rho * omega)).items<double>());
}
