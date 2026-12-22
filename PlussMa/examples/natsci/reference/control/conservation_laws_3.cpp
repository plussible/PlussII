#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(1));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, 0.0,   0.0, -1.0,   0.0, 1.0}).reshape({4, 2});
  const auto g = ctl::conservation_laws(stoich);
  out.writeln("shape =", g.sizes());
  out.writeln("Gamma N =", g.matmul(stoich).abs().amax().item<double>());
  out.writeln("Gamma Gamma^T - I =", g.matmul(g.t()).sub(pluss::series::eye(2, pluss::Config{}.with_dtype(pluss::ScalarType::Float64))).abs().amax().item<double>());
}
