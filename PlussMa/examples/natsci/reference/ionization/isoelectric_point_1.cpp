#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // an amino-acid-like molecule: an amine of pK 9.6 (a base) and a carboxyl of pK 2.3 (an acid)
  const auto counts = pluss::make_series({1.0, 1.0}), pka = pluss::make_series({9.6, 2.3}), sign = pluss::make_series({1.0, -1.0});
  out.writeln("pI =", ion::isoelectric_point(counts, pka, sign).item<double>());
}
