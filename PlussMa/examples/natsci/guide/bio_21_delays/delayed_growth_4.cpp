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

namespace delay = population::delay;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto f = [](const pluss::Series &n, const pluss::Series &nd) { return delay::hutchinson_rate(n, nd, 1.0, 1.0); };
  const auto history = [](double) { return vec({0.5}); };
  try { (void)delay::integrate(f, history, 0.0, 10.0, 50); } catch (const pluss::Error &e) { out.writeln("zero delay:   ", e.message()); }
  try { (void)delay::integrate(f, history, -1.0, 10.0, 50); } catch (const pluss::Error &e) { out.writeln("negative delay: ", e.message()); }
  try { (void)delay::integrate(f, history, 1.0, 10.0, 0); } catch (const pluss::Error &e) { out.writeln("no steps per delay: ", e.message()); }
  // a history of zero density never grows: the delayed logistic has n = 0 as a steady state
  const auto zero = [](double) { return vec({0.0}); };
  const auto path = delay::integrate(f, zero, 1.0, 20.0, 50);
  out.writeln("history 0: density at the end = ", flat(path.states.back())[0], " (extinction is a steady state)");
}
