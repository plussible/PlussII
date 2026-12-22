#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto alpha = pluss::make_series({0.5, 1.0, 2.0, 4.0, 8.0});
  const auto ones = alpha.mul(0.0).add(1.0);
  const auto tau = hemo::womersley_wall_shear(ones, alpha, alpha.square(), 1.0, 1.0, ones);  // R = rho = mu = 1: omega = alpha^2
  out.writeln("alpha    =", alpha.items<double>());
  out.writeln("|tau_w|  =", tau.abs().items<double>());
  out.writeln("phase    =", tau.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}
