#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({-0.3, 1.0, -1.0, -0.3}).reshape({2, 2});
  out.writeln("abscissa =", com::spectral_abscissa(a).item<double>(), " exact -0.3");
}
