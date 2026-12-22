#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  out.writeln("q =", bd::ultimate_extinction(pluss::make_series({0.25, 0.25, 0.5})).item<double>(), " exact 0.5");
}
