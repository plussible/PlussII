#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto radius = pluss::make_series({12.5e-3, 2.0e-3, 0.1e-3, 0.004e-3});
  const auto omega = radius.mul(0.0).add(2.0 * std::numbers::pi * 1.2);
  out.writeln("radius (mm) =", radius.mul(1e3).items<double>());
  out.writeln("alpha       =", hemo::womersley_number(radius, omega, 1060.0, 3.5e-3).items<double>());
}
