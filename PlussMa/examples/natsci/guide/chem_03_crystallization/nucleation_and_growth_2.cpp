#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace crystallization = chemistry::crystallization;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // temperature and nucleation at a supersaturation of 3: critical radius, barrier in kT, and log10 of the rate
  const auto temperature = vec({280.0, 300.0, 320.0});
  const auto s = vec({3.0, 3.0, 3.0});
  const double gamma = 0.03, vm = 3.0e-29;
  out.writeln("temperature (K)         ", flat(temperature));
  out.writeln("critical radius (nm)    ", flat(crystallization::critical_radius(s, gamma, vm, temperature).mul(1e9)));
  out.writeln("barrier / kT            ", flat(crystallization::nucleation_barrier(s, gamma, vm, temperature).div(temperature.mul(1.380649e-23))));
  out.writeln("log10 rate              ", flat(crystallization::nucleation_rate(s, 1.0e30, gamma, vm, temperature).log10()));
}
