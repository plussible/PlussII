#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto c = hemo::moens_korteweg(0.4e6, 1.5e-3, 1060.0, pluss::make_series({12.5e-3}));
  out.writeln("c0 =", c.items<double>(), "m/s");
}
