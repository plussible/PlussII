#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto times = pluss::series::arange(0.0, 8.0, 1.0, pluss::ScalarType::Float64);
  const auto counts = times.mul(0.1).exp().mul(100.0);
  const auto e = bd::dennis_estimate(counts, times);
  out.writeln("mu =", e.mu.item<double>(), " sigma2 =", e.sigma2.item<double>());
}
