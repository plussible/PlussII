#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto ph = pluss::make_series({4.0, 6.0, 8.0});
  const auto a = ph.neg().add(5.0).mul(std::log(10.0)).exp(), b = ph.neg().add(7.0).mul(std::log(10.0)).exp();
  out.writeln("ln Z       =", lk::ln_partition_independent(pluss::make_series({1.0, 1.0}), pluss::make_series({5.0, 7.0}), ph).items<double>());
  out.writeln("enumerated =", a.add(b).add(a.mul(b)).add(1.0).log().items<double>());
}
