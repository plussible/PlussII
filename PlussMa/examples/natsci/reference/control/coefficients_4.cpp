#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(1));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const auto elasticity = pluss::make_series({1.0, -0.5, 0.0,   0.0, 2.0, -1.0}).reshape({2, 3});
  const auto gamma = ctl::conservation_laws(stoich);
  const auto c = ctl::coefficients(stoich, elasticity, gamma);
  out.writeln("Gamma C^S =", gamma.matmul(c.concentration).abs().amax().item<double>());
  try {
    ctl::coefficients(stoich, elasticity);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
