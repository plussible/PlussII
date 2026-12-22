#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // an amino-acid-like molecule: an amine of pK 9.6 (a base) and a carboxyl of pK 2.3 (an acid)
  const auto counts = pluss::make_series({1.0, 1.0}), pka = pluss::make_series({9.6, 2.3}), sign = pluss::make_series({1.0, -1.0});
  const auto ph = pluss::make_series({1.0, 2.3, 4.0, 5.95, 8.0, 9.6, 12.0});
  out.writeln("pH     =", ph.items<double>());
  out.writeln("charge =", ion::charge(counts, pka, sign, ph).items<double>());
  const auto base = ph.sub(9.6).mul(std::log(10.0)).exp().add(1.0).reciprocal();
  const auto acid = ph.neg().add(2.3).mul(std::log(10.0)).exp().add(1.0).reciprocal();
  out.writeln("closed =", base.sub(acid).items<double>());
}
