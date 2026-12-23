#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace population = biology::population;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace ipm = population::ipm;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  try { (void)ipm::mesh(0.0, 10.0, 1); } catch (const pluss::Error &e) { out.writeln("one mesh point:  ", e.message()); }
  try { (void)ipm::mesh(10.0, 0.0, 50); } catch (const pluss::Error &e) { out.writeln("reversed bounds: ", e.message()); }
  // the mesh must reach every size the kernel sends plants to: plants that would grow past the upper bound simply disappear from the model
  const ipm::Kernel growth = [](const pluss::Series &zp, const pluss::Series &z) {
    return ipm::gaussian_density(zp, z.mul(0.9).add(1.0), z.mul(0.0).add(0.8));   // every plant survives and grows to about 0.9 z + 1
  };
  for (double upper : {4.0, 10.0}) {
    const auto m = ipm::mesh(0.0, upper, 100);
    const auto a = ipm::discretize(growth, m);
    const auto kept = flat(a.sum(0));          // the share of each column's offspring that lands on the mesh
    out.writeln("mesh up to ", upper, ": a plant of size 0.5 keeps ", kept[std::int64_t(0.5 / upper * 100)], " of its offspring on the mesh, a plant of size 3 keeps ", kept[std::int64_t(3.0 / upper * 100)]);
  }
  // a population with R0 of one or less does not spread, and the speed formula has no minimum to find
  const auto mgf = [](const pluss::Series &s) { return s.square().mul(2.0).exp(); };
  try { (void)ipm::spreading_speed(vec({std::log(0.5)}), mgf, 5.0); } catch (const pluss::Error &e) { out.writeln("R0 = 0.5: ", e.message()); }
}
