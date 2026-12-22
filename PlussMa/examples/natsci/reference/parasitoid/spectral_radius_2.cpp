#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double theta = 40.0 * std::numbers::pi / 180.0;
  const auto a = pluss::make_series({std::cos(theta), -std::sin(theta), std::sin(theta), std::cos(theta)}).reshape({2, 2}).mul(1.05);
  out.writeln("radius =", par::spectral_radius(a).item<double>());
}
