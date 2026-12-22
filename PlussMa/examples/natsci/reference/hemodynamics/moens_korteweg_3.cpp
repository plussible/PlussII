#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto radius = pluss::make_series({12.5e-3, 4.0e-3, 1.5e-3});
  const auto h = pluss::make_series({1.5e-3, 0.8e-3, 0.4e-3});
  const auto e = pluss::make_series({0.4e6, 0.9e6, 1.5e6});
  out.writeln("R (mm)   =", radius.mul(1e3).items<double>());
  out.writeln("c0 (m/s) =", hemo::moens_korteweg(e, h, 1060.0, radius).items<double>());
}
