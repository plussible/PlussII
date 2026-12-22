#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto ph = pluss::make_series({2.0, 5.0, 7.5, 9.0, 12.0});
  const auto t1 = ph.neg().add(9.0).mul(std::log(10.0)).exp(), t2 = ph.mul(-2.0).add(15.0).mul(std::log(10.0)).exp();
  out.writeln("ln Z   =", lk::ln_partition_polyprotic(pluss::make_series({9.0, 15.0}), ph).items<double>());
  out.writeln("direct =", t1.add(t2).add(1.0).log().items<double>());
}
