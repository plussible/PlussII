#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(6));
  const double rho = 1060.0, r = 0.01, omega = 1.0, alpha = 0.1, a = 1.0;
  const auto q = hemo::womersley_flow(pluss::make_series({r}), pluss::make_series({alpha}), pluss::make_series({omega}), rho, pluss::make_series({a}));
  out.writeln("Re Q =", q.re.items<double>());
  out.writeln("Im Q =", q.im.items<double>());
  out.writeln("Poiseuille value =", std::numbers::pi * r * r * a * alpha * alpha / (8.0 * rho * omega));
}
