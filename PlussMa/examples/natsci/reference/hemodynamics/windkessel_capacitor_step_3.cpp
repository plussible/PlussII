#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto pc = pluss::make_series({0.0, 0.0, 0.0});
  const auto flow = pluss::make_series({1.0, 1.0, 1.0});
  const auto compliance = pluss::make_series({10.0, 0.1, 0.001});  // R = 1, so R C = compliance
  const auto p = hemo::windkessel_capacitor_step(pc, flow, 1.0, 1.0, compliance);
  out.writeln("dt / (R C)        =", compliance.reciprocal().items<double>());
  out.writeln("Pc after the step =", p.items<double>(), " (steady value 1)");
}
