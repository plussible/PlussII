#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const std::int64_t m = 16;
  const auto angle = pluss::series::arange(0.0, 1.0 * m, 1.0, pluss::ScalarType::Float64).mul(2.0 * std::numbers::pi / m);
  const auto n = angle.cos().add(2.0);
  const double d = 0.3;
  const auto next = par::ring_step([](const pluss::Series &x) { return x; }, n, d);
  out.writeln("total before and after =", n.sum().item<double>(), next.sum().item<double>());
  const double factor = 1.0 - d + d * std::cos(2.0 * std::numbers::pi / m);
  out.writeln("largest difference from the exact decay =", next.sub(angle.cos().mul(factor).add(2.0)).abs().amax().item<double>());
}
