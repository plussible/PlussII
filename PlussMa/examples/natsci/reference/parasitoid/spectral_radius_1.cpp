#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.5, 0.0, 0.0, -0.8,   0.6, 1.0, 0.0, 0.2,   0.0, -0.9, 0.9, 0.0}).reshape({3, 2, 2});
  out.writeln("radius =", par::spectral_radius(a).items<double>());
}
