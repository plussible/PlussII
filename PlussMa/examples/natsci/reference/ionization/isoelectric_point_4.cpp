#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // an amino-acid-like molecule: an amine of pK 9.6 (a base) and a carboxyl of pK 2.3 (an acid)
  const auto counts = pluss::make_series({1.0, 1.0}), pka = pluss::make_series({9.6, 2.3}), sign = pluss::make_series({1.0, -1.0});
  try {
    ion::isoelectric_point(counts, pka, sign, 8.0, 4.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
