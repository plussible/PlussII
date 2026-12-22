#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto area = pluss::make_series({4.9e-4, 4.9e-4, 4.9e-4});
  const auto compliance = pluss::make_series({4.0e-8, 2.0e-8, 1.0e-8});
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("dA/dP =", compliance.items<double>());
  out.print_defaults(PrintOptions{}.fixed(3));
  out.writeln("c     =", hemo::bramwell_hill(area, 1060.0, compliance).items<double>(), "m/s");
}
