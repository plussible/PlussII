#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto n = ion::protein_groups({"AGGG", "MGGG", "PGGG", "GGGG"});
  out.writeln("N terminus pK =", n.pka.select(1, 0).items<double>());
  const auto c = ion::protein_groups({"GGGD", "GGGE", "GGGG"});
  out.writeln("C terminus pK =", c.pka.select(1, 1).items<double>());
}
