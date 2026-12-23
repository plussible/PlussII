#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace hemo = biology::biomechanics::hemodynamics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // blood: density 1060 kg/m^3, viscosity 3.5e-3 Pa s. An artery 0.3 m long, radius 4 mm; resistance in Pa s / m^3
  const double density = 1060.0, viscosity = 3.5e-3;
  const auto radius = vec({0.002, 0.004, 0.008});
  out.writeln("radius (mm)                  ", flat(radius.mul(1000.0)));
  out.writeln("Poiseuille resistance (MPa s/m^3) ", flat(hemo::poiseuille_resistance(viscosity, 0.3, radius).mul(1e-6)));
  // the pulse repeats at 1.2 Hz: how oscillatory is the flow?
  const double omega = 2.0 * 3.141592653589793 * 1.2;
  out.writeln("Womersley number             ", flat(hemo::womersley_number(radius, vec({omega, omega, omega}), density, viscosity)));
  // speed of the pressure wave in an artery with a 1 mm wall of Young's modulus 0.4 MPa
  out.writeln("pulse-wave speed (m/s)       ", flat(hemo::moens_korteweg(4.0e5, 1.0e-3, density, radius)));

  // three-element Windkessel: characteristic 0.05, peripheral resistance 1.0 (both in 1e8 Pa s/m^3), compliance 1e-8 m^3/Pa
  const auto w = vec({0.0, 1.0, 5.0, 10.0, 30.0});
  const auto z = hemo::windkessel3_impedance(w, 0.05e8, 1.0e8, 1.0e-8);
  out.writeln("frequency (rad/s)            ", flat(w));
  out.writeln("impedance modulus (1e8)      ", flat(z.abs().mul(1e-8)));
}
