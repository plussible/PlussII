#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace crystallization = chemistry::crystallization;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the Avrami exponent tells how the crystals grow: n = 1 (needles), 2 (discs), 3 (spheres), 4 (spheres with steady nucleation). Same rate constant, same times
  const auto t = vec({1.0, 2.0, 4.0, 6.0, 8.0});
  out.writeln("time                  ", t);
  for (double n : {1.0, 2.0, 3.0, 4.0}) out.writeln("n = ", n, ", k = 0.05      ", crystallization::jmak_fraction(t, 0.05, n));
  // recover the exponent from a noisy-looking curve of 3 numbers
  const auto fit = crystallization::avrami_fit(t, crystallization::jmak_fraction(t, 0.05, 2.5));
  out.writeln("fit of an n = 2.5 curve: exponent ", fit.exponent, ", rate ", fit.rate);
}
