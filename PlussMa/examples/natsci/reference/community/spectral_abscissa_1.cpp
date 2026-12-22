#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({-1.0, 0.0, 0.0, -2.0}).reshape({2, 2});
  out.writeln("abscissa =", com::spectral_abscissa(a).item<double>(), " exact -1");
}
