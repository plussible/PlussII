#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 20;
  auto g = sp::box({n}, {1.0});
  const double h = g.axes[0].spacing();
  const auto u = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(3.0 * h).add(1.0);
  out.writeln("no-flux ends, largest |lap u| =", sp::laplacian(u, g).abs().amax().item<double>());
  g.axes[0].lower_value = -3.0;
  g.axes[0].upper_value = 3.0;
  out.writeln("fluxes -3 and 3, largest |lap u| =", sp::laplacian(u, g).abs().amax().item<double>());
}
