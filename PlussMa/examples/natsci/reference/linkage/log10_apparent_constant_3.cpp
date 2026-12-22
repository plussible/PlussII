#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(1));
  const auto counts = pluss::make_series({1.0, 2.0}), pka = pluss::make_series({6.0, 9.0});
  const auto ph = pluss::series::arange(1, 14, 1, pluss::ScalarType::Float64);
  const auto z = lk::ln_partition_independent(counts, pka, ph);
  const auto k = lk::log10_apparent_constant(pluss::make_series({5.0}), z, z);
  out.writeln("largest deviation from log10 K_ref =", k.sub(5.0).abs().amax().item<double>());
}
