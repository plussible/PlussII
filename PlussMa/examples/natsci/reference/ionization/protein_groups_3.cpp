#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto g = ion::protein_groups({"kkrdecyh", "GGG"});
  out.writeln("shape =", g.counts.sizes());
  out.writeln("first  (N, C, K, R, H, D, E, C, Y) =", g.counts.select(0, 0).items<double>());
  out.writeln("second (N, C, K, R, H, D, E, C, Y) =", g.counts.select(0, 1).items<double>());
}
