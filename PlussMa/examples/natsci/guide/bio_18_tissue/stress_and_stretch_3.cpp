#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace tissue = biology::biomechanics::tissue;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // simple shear: shear stress and the normal-stress difference (the Poynting effect) against the amount of shear, for a neo-Hookean solid with modulus 1
  const auto gamma = vec({0.1, 0.25, 0.5, 1.0, 2.0});
  const auto s = tissue::simple_shear(tissue::neo_hookean(1.0), gamma);
  out.writeln("amount of shear              ", gamma);
  out.writeln("shear stress                 ", s.shear_stress);
  out.writeln("normal stress difference     ", s.normal_difference);
  // the Ogden model with three terms in uniaxial and equibiaxial tension
  const auto mu = vec({1.2, 0.02, -0.01}), alpha = vec({2.0, 8.0, -2.0});
  const auto lam = vec({1.2, 1.5, 2.0});
  out.writeln("Ogden uniaxial at stretch 1.2, 1.5, 2   ", tissue::ogden_uniaxial(lam, mu, alpha));
  out.writeln("Ogden small-strain shear modulus        ", tissue::ogden_shear_modulus(mu, alpha));
}
