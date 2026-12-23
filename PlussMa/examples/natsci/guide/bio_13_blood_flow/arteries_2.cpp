#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace hemo = biology::biomechanics::hemodynamics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // impedance of the two-element and three-element Windkessel (R = 1e8, C = 1e-8, Zc = 0.05e8): modulus and phase at five frequencies
  const auto w = vec({0.5, 1.0, 5.0, 20.0, 100.0});
  const auto z2 = hemo::windkessel2_impedance(w, 1.0e8, 1.0e-8), z3 = hemo::windkessel3_impedance(w, 0.05e8, 1.0e8, 1.0e-8);
  out.writeln("frequency (rad/s)        ", flat(w));
  out.writeln("two-element modulus      ", flat(z2.abs().mul(1e-8)));
  out.writeln("three-element modulus    ", flat(z3.abs().mul(1e-8)));
  out.writeln("two-element phase (rad)  ", flat(z2.arg()));
  // the capacitor pressure during diastole: exact decay with the time constant R C = 1 s
  const auto pc = vec({100.0});
  const auto flow = vec({0.0});
  out.writeln("pressure after 0.5, 1, 2 s of diastole = ", std::vector<double>{flat(hemo::windkessel_capacitor_step(pc, flow, 0.5, 1.0e8, 1.0e-8))[0], flat(hemo::windkessel_capacitor_step(pc, flow, 1.0, 1.0e8, 1.0e-8))[0], flat(hemo::windkessel_capacitor_step(pc, flow, 2.0, 1.0e8, 1.0e-8))[0]});
}
