#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto omega = pluss::make_series({1.0, 4.0, 16.0});
  const auto alpha = hemo::womersley_number(omega.mul(0.0).add(0.01), omega, 1060.0, 3.5e-3);
  out.writeln("omega         =", omega.items<double>());
  out.writeln("alpha         =", alpha.items<double>());
  out.writeln("alpha / alpha(1) =", alpha.div(alpha.select(0, 0)).items<double>());
}
