#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"GGGG", "GKKKG", "GDEDEG", "GHCYG"});
  const auto pi = ion::isoelectric_point(g.counts, g.pka, g.sign);
  out.writeln("pI     =", pi.items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("charge =", ion::charge(g.counts, g.pka, g.sign, pi).items<double>());
}
