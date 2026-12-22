#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto rows = vr::resample(3, 5, 4);
  out.writeln("shape =", rows.sizes());
  for (int r = 0; r < 3; ++r)
    out.writeln(rows.select(0, r).items<double>());
}
