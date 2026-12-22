#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto one = pluss::make_series({1.0}), ref = pluss::make_series({8.0});
  const auto ph = pluss::make_series({3.0, 5.0, 6.0, 8.0});
  const double h = 1e-5;
  const auto k = [&](const pluss::Series &p) {
    return lk::log10_apparent_constant(ref, lk::ln_partition_independent(one, pluss::make_series({4.0}), p), lk::ln_partition_independent(one, pluss::make_series({7.0}), p));
  };
  out.writeln("slope     =", k(ph.add(h)).sub(k(ph.sub(h))).div(2.0 * h).items<double>());
  const auto f = [&](double p) { return ph.neg().add(p).mul(std::log(10.0)).neg().exp().add(1.0).reciprocal(); };
  out.writeln("<H> start - <H> product =", f(7.0).sub(f(4.0)).items<double>());
}
