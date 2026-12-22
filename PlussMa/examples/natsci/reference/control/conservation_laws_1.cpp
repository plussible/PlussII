#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const auto g = ctl::conservation_laws(stoich);
  out.writeln("shape =", g.sizes(), " |law| =", g.abs().reshape({3}).items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("Gamma N =", g.matmul(stoich).abs().amax().item<double>());
}
