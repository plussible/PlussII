#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"GHHHHHHHHG"});
  const auto ph = pluss::make_series({3.0, 4.5, 5.5, 6.0, 6.5, 7.5, 9.0});
  out.writeln("pH   =", ph.items<double>());
  out.writeln("beta =", ion::buffer_capacity(g.counts.select(0, 0), g.pka.select(0, 0), g.sign, ph).items<double>());
}
