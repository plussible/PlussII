#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto e = pluss::make_series({0.2e6, 0.4e6, 0.8e6, 1.6e6});
  const auto c = hemo::moens_korteweg(e, 1.5e-3, 1060.0, e.mul(0.0).add(12.5e-3));
  out.writeln("E (Pa)     =", e.items<double>());
  out.writeln("c0 (m/s)   =", c.items<double>());
  out.writeln("c0 / c0(1) =", c.div(c.select(0, 0)).items<double>());
}
