#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto log10_beta = pluss::make_series({12.35, 19.55, 21.70});
  const auto ph = pluss::make_series({-30.0, 2.15, 7.2, 12.35, 40.0});
  out.writeln("ln Z       =", lk::ln_partition_polyprotic(log10_beta, ph).items<double>());
  out.writeln("asymptote at pH -30 =", std::log(10.0) * (21.70 + 90.0));
}
