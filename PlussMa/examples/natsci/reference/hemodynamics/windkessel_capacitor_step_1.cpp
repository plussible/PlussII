#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  auto p = pluss::make_series({0.0});
  const auto q = pluss::make_series({2.0});
  for (int step = 0; step <= 5; ++step) {
    out.writeln("t =", step, " Pc =", p.items<double>());
    p = hemo::windkessel_capacitor_step(p, q, 1.0, 1.5, 1.0);
  }
  out.writeln("steady value R Q =", 1.5 * 2.0);
}
