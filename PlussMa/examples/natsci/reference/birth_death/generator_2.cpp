#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto q = bd::generator(pluss::make_series({0.0, 1.0, 1.0, 0.0}), pluss::make_series({0.0, 0.5, 1.0, 1.5}));
  for (int n = 0; n < 4; ++n)
    out.writeln("row", n, q.select(0, n).items<double>());
}
