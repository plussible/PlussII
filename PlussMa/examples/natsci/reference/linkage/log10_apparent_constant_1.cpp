#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto one = pluss::make_series({1.0});
  const auto ph = pluss::make_series({2.0, 4.0, 5.5, 7.0, 9.0, 11.0});
  const auto free_state = lk::ln_partition_independent(one, pluss::make_series({7.0}), ph);
  const auto complex_state = lk::ln_partition_independent(one, pluss::make_series({4.0}), ph);
  out.writeln("pH            =", ph.items<double>());
  out.writeln("log10 K_app   =", lk::log10_apparent_constant(pluss::make_series({8.0}), complex_state, free_state).items<double>());
}
