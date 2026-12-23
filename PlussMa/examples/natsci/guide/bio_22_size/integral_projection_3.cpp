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
  // seeds disperse by a kernel with a moment generating function M(s); the spreading speed of the population is min over s of ln(R0 M(s)) / s
  // Gaussian dispersal with standard deviation 2: M(s) = exp(s^2 sd^2 / 2); R0 = 1.5, 3 and 10
  const auto ln_r0 = vec({std::log(1.5), std::log(3.0), std::log(10.0)});
  const auto mgf = [](const pluss::Series &s) { return s.square().mul(2.0).exp(); };
  out.writeln("spreading speed (distance per generation) = ", flat(ipm::spreading_speed(ln_r0, mgf, 5.0)));
  out.writeln("closed form sd sqrt(2 ln R0)              = ", std::vector<double>{2.0 * std::sqrt(2.0 * std::log(1.5)), 2.0 * std::sqrt(2.0 * std::log(3.0)), 2.0 * std::sqrt(2.0 * std::log(10.0))});
}
