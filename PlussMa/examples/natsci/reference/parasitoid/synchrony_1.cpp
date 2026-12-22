#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln(par::synchrony(pluss::make_series({3.0, 3.0, 3.0, 3.0})).item<double>(), par::synchrony(pluss::make_series({0.0, 2.0})).item<double>());
}
