#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({-1.2, 0.0, 0.0, 0.3}).reshape({2, 2});
  out.writeln("radius =", par::spectral_radius(a).item<double>());
}
