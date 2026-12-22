#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto ph = pluss::make_series({3.0, 5.0, 6.5, 8.0, 10.0});
  out.writeln("ln Z   =", lk::ln_partition_independent(pluss::make_series({1.0}), pluss::make_series({6.5}), ph).items<double>());
  out.writeln("closed =", ph.neg().add(6.5).mul(std::log(10.0)).exp().add(1.0).log().items<double>());
}
