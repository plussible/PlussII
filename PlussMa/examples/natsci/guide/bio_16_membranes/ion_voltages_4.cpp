#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
namespace membrane = biology::biophysics::membrane;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // a concentration of zero makes the Nernst voltage infinite
  try { out.writeln("zero inside: ", membrane::nernst(vec({4.0}), vec({0.0}), 1.0, 26.7)); }
  catch (const pluss::Error &e) { out.writeln("zero inside: ", e.message()); }
  // the valence carries the sign: chloride is -1, and the same call with +1 gives the opposite voltage
  out.writeln("chloride with valence -1 and +1: ", std::vector<double>{(membrane::nernst(vec({110.0}), vec({10.0}), -1.0, 26.7)).reshape({-1}).select(0, 0).item<double>(), (membrane::nernst(vec({110.0}), vec({10.0}), 1.0, 26.7)).reshape({-1}).select(0, 0).item<double>()});
  // the thermal voltage is in millivolts here: 0.0267 (volts) gives a voltage a thousand times too small
  out.writeln("potassium with RT/F = 26.7 and 0.0267: ", std::vector<double>{(membrane::nernst(vec({4.0}), vec({140.0}), 1.0, 26.7)).reshape({-1}).select(0, 0).item<double>(), (membrane::nernst(vec({4.0}), vec({140.0}), 1.0, 0.0267)).reshape({-1}).select(0, 0).item<double>()});
  // the Hodgkin-Huxley state is (V, m, h, n): four numbers
  try { (void)membrane::hodgkin_huxley_rate(vec({0.0, 0.05}), 0.0); out.writeln("two numbers accepted"); }
  catch (const pluss::Error &e) { out.writeln("two numbers: ", e.message()); }
}
