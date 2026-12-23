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
  // soft tissue stiffens sharply: the exponential Fung model and the limiting-chain Gent model, with their small-strain shear moduli printed first
  const auto fung = tissue::fung(0.5, 5.0), gent = tissue::gent(1.0, 2.0), neo = tissue::neo_hookean(1.0);
  const auto like = vec({0.0});
  out.writeln("initial shear modulus: Fung ", flat(tissue::initial_shear_modulus(fung, like)), ", Gent ", flat(tissue::initial_shear_modulus(gent, like)), ", neo-Hookean ", flat(tissue::initial_shear_modulus(neo, like)));
  const auto lambda = vec({1.0, 1.1, 1.2, 1.3, 1.4});
  out.writeln("stretch             ", flat(lambda));
  out.writeln("Fung                ", flat(tissue::uniaxial_stress(fung, lambda)));
  out.writeln("Gent                ", flat(tissue::uniaxial_stress(gent, lambda)));
}
