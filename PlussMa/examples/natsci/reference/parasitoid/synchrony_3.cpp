#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto lattices = pluss::make_series({0.4, 0.4, 0.4, 0.4,   0.1, 0.9, 0.2, 0.8}).reshape({2, 4});
  out.writeln("spread =", par::synchrony(lattices).items<double>());
}
