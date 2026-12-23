#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
namespace tissue = biology::biomechanics::tissue;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a stretch ratio is the new length over the old one: 1.2, not 20 (percent) and not 0.2 (strain)
  const auto neo = tissue::neo_hookean(1.0);
  out.writeln("stress at stretch 1.2, 0.2 (strain by mistake), 20 (percent by mistake): ", flat(tissue::uniaxial_stress(neo, vec({1.2, 0.2, 20.0}))));
  // a stretch of zero or less has no meaning
  try { out.writeln("stretch 0 and -1: ", flat(tissue::uniaxial_stress(neo, vec({0.0, -1.0})))); }
  catch (const pluss::Error &e) { out.writeln("stretch 0 and -1: ", e.message()); }
  // the Gent model has a limiting stretch: beyond it no stress is defined
  const auto gent = tissue::gent(1.0, 2.0);
  out.writeln("Gent stress at stretch 1.5: ", flat(tissue::uniaxial_stress(gent, vec({1.5}))));
  try { out.writeln("Gent stress at stretch 2.5: ", flat(tissue::uniaxial_stress(gent, vec({2.5})))); }
  catch (const pluss::Error &e) { out.writeln("Gent stress at stretch 2.5: ", e.message()); }
  // uniaxial and equibiaxial pulls are not interchangeable
  out.writeln("stretch 2: uniaxial, equibiaxial = ", std::vector<double>{flat(tissue::uniaxial_stress(neo, vec({2.0})))[0], flat(tissue::equibiaxial_stress(neo, vec({2.0})))[0]});
}
