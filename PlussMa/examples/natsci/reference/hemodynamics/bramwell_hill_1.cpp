#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto c = hemo::bramwell_hill(pluss::make_series({4.909e-4}), 1060.0, pluss::make_series({2.2e-8}));
  out.writeln("c =", c.items<double>(), "m/s");
}
