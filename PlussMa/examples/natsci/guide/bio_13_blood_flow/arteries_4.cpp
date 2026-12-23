#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace hemo = biology::biomechanics::hemodynamics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double pi = 3.141592653589793;
  // everything is in SI units: a radius of 4 (millimetres typed as a number) is four metres
  out.writeln("resistance for radius 0.004 m and 4 (mm by mistake): ", flat(hemo::poiseuille_resistance(3.5e-3, 0.3, vec({0.004, 4.0}))));
  // omega is in radians per second, not hertz
  out.writeln("Womersley number with 1.2 (Hz by mistake) and 2 pi 1.2 rad/s: ", flat(hemo::womersley_number(vec({0.004, 0.004}), vec({1.2, 2.0 * pi * 1.2}), 1060.0, 3.5e-3)));
  // Young's modulus is in pascals: 0.4 MPa is 4e5, and 0.4 typed as megapascals gives a wave speed about a thousand times too small
  out.writeln("pulse-wave speed for E = 0.4 MPa and for 0.4 (megapascals typed as a bare number): ", std::vector<double>{flat(hemo::moens_korteweg(4.0e5, 1.0e-3, 1060.0, vec({0.004})))[0], flat(hemo::moens_korteweg(0.4, 1.0e-3, 1060.0, vec({0.004})))[0]});
}
