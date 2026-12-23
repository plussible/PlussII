#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
namespace gene = systems::gene_networks;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the repressilator state is three mRNAs followed by three proteins: six numbers, not three
  const auto rate = [](const pluss::Series &s) { return gene::repressilator_rate(s, 216.0, 0.216, 5.0, 2.0); };
  try { (void)dynamics::simulate(rate, vec({0.0, 0.0, 0.0}), 0.0, 1.0, 100); out.writeln("three numbers accepted"); }
  catch (const pluss::Error &e) { out.writeln("three numbers: ", e.message()); }
  // a toggle switch started exactly on the diagonal stays there, even though that state is unstable
  const auto toggle = [](const pluss::Series &s) { return gene::toggle_switch_rate(s, 5.0, 5.0, 2.0, 2.0); };
  out.writeln("start (2, 2):            ", flat(dynamics::simulate(toggle, vec({2.0, 2.0}), 0.0, 60.0, 3000)));
  out.writeln("start (2, 2.000001):     ", flat(dynamics::simulate(toggle, vec({2.0, 2.000001}), 0.0, 60.0, 3000)));
  // with steps that are too coarse the integration is not trustworthy; compare two step counts
  const auto fast = [](const pluss::Series &s) { return gene::goodwin_rate(s, 1.0, 0.1, 0.1, 12.0); };
  out.writeln("Goodwin, n = 12, 300 steps:   ", flat(dynamics::simulate(fast, vec({0.5, 0.5, 0.5}), 0.0, 600.0, 300)));
  out.writeln("Goodwin, n = 12, 12000 steps: ", flat(dynamics::simulate(fast, vec({0.5, 0.5, 0.5}), 0.0, 600.0, 12000)));
}
