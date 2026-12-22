#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const std::int64_t n = 300, replicates = 40;
  const auto rows = vr::resample(replicates, n, 12);
  const auto ids = pluss::series::arange(0.0, 1.0 * n, 1.0, pluss::ScalarType::Float64);
  const auto drawn = rows.unsqueeze(-1).eq(ids).any(1);
  out.writeln("fraction drawn =", drawn.to(pluss::ScalarType::Float64).mean().item<double>(), " exact", 1.0 - std::exp(-1.0));
  out.writeln("smallest and largest index =", rows.amin().item<double>(), rows.amax().item<double>());
}
