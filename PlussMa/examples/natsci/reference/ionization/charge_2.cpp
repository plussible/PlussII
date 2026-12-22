#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"GGKGG", "GGDGEG", "GHHHG"});
  const auto ph = pluss::make_series({7.0, 7.0, 7.0});
  out.writeln("charge at pH 7 =", ion::charge(g.counts, g.pka, g.sign, ph).items<double>());
}
