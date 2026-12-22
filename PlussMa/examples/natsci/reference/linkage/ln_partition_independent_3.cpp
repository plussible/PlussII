#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto counts = pluss::make_series({2.0, 1.0}), pka = pluss::make_series({6.0, 8.0});
  const auto ph = pluss::make_series({4.0, 6.0, 7.5, 9.0});
  const double h = 1e-5;
  const auto up = lk::ln_partition_independent(counts, pka, ph.add(h)), down = lk::ln_partition_independent(counts, pka, ph.sub(h));
  out.writeln("from ln Z =", down.sub(up).div(2.0 * h * std::log(10.0)).items<double>());
  const auto f = [&](double n, double p) { return ph.neg().add(p).mul(std::log(10.0)).neg().exp().add(1.0).reciprocal().mul(n); };
  out.writeln("closed    =", f(2.0, 6.0).add(f(1.0, 8.0)).items<double>());
}
