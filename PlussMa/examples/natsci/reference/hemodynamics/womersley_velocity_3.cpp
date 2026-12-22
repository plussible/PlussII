#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto alpha = pluss::make_series({0.1, 1.0, 3.0, 10.0, 30.0});
  const auto ones = alpha.mul(0.0).add(1.0);
  const auto u = hemo::womersley_velocity(ones, alpha, ones, 1.0, ones);
  out.writeln("alpha      =", alpha.items<double>());
  out.writeln("|u(wall)|  =", u.abs().items<double>());
}
