#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"MKVHEDKRCY"});
  const auto ph = pluss::series::arange(2, 14, 1, pluss::ScalarType::Float64);
  out.writeln("pH     =", ph.items<double>());
  out.writeln("charge =", ion::charge(g.counts.select(0, 0), g.pka.select(0, 0), g.sign, ph).items<double>());
}
