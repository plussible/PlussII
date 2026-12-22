#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto g = ion::protein_groups({"MKVHEDKRCY"});
  out.writeln("counts =", g.counts.select(0, 0).items<double>());
  out.writeln("pK     =", g.pka.select(0, 0).items<double>());
  out.writeln("sign   =", g.sign.items<double>());
}
