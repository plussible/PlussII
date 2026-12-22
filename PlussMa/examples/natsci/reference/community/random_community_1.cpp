#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto m = com::random_community(4, 1, 0.5, 1.0, 0.0, 1.0, 7);
  out.writeln("shape =", m.sizes());
  for (int i = 0; i < 4; ++i)
    out.writeln(m.select(0, 0).select(0, i).items<double>());
}
