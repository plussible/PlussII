#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto log10_beta = pluss::make_series({9.0, 15.0, 6.0, 10.0}).reshape({2, 2});
  const auto ph = pluss::make_series({7.0, 5.0});
  const auto z = lk::ln_partition_polyprotic(log10_beta, ph);
  out.writeln("shape =", z.sizes(), " ln Z =", z.items<double>());
  const auto first = lk::ln_partition_polyprotic(log10_beta.select(0, 0), pluss::make_series({7.0}));
  out.writeln("first lane alone =", first.items<double>());
}
