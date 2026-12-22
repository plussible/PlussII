#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto m = st::leslie(pluss::make_series({0.0, 1.2, 2.5, 1.0}), pluss::make_series({0.6, 0.5, 0.3}));
  out.writeln("shape =", m.sizes());
  for (int i = 0; i < 4; ++i)
    out.writeln(m.select(0, i).items<double>());
}
