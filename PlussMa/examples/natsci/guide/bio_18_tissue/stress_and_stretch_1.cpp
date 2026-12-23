#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace tissue = biology::biomechanics::tissue;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // stress in a rubber-like solid pulled to stretch ratios 1 to 3 (Cauchy stress in units of the shear modulus 1): the neo-Hookean and Mooney-Rivlin models
  const auto lambda = vec({1.0, 1.2, 1.5, 2.0, 2.5, 3.0});
  out.writeln("stretch                      ", flat(lambda));
  out.writeln("neo-Hookean, uniaxial        ", flat(tissue::uniaxial_stress(tissue::neo_hookean(1.0), lambda)));
  out.writeln("Mooney-Rivlin, uniaxial      ", flat(tissue::uniaxial_stress(tissue::mooney_rivlin(0.3, 0.2), lambda)));
  out.writeln("neo-Hookean, equibiaxial     ", flat(tissue::equibiaxial_stress(tissue::neo_hookean(1.0), lambda)));
}
