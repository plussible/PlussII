#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto one = pluss::make_series({1.0});
  const auto ph = pluss::make_series({3.0, 5.0, 7.0, 9.0});
  const auto k = lk::log10_apparent_constant(pluss::make_series({8.0}), lk::ln_partition_independent(one, pluss::make_series({4.0}), ph), lk::ln_partition_independent(one, pluss::make_series({7.0}), ph));
  const auto total = ph.mul(0.0).add(1e-6);
  out.writeln("pH          =", ph.items<double>());
  out.writeln("log10 K_app =", k.items<double>());
  out.writeln("complex     =", lk::bound_complex(total, total, k).items<double>());
}
