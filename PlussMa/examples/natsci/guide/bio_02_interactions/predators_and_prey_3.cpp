#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace inter = population::interaction;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // Rosenzweig-MacArthur: logistic prey (r = 1, K = 1.5) eaten with a Holling II response (a = 1, h = 0.5), converted at 0.5, predators die at 0.2
  const auto rate = [](const pluss::Series &s) { return inter::rosenzweig_macarthur_rate(s, 1.0, 1.5, 1.0, 0.5, 0.5, 0.2); };
  // the same community started with few and with many predators
  const auto start = vec({1.5, 0.1, 1.5, 2.0}).reshape({2, 2});
  for (double t : {5.0, 20.0, 60.0}) out.writeln("time ", t, "  (prey, predators) per start = ", flat(dynamics::simulate(rate, start, 0.0, t, 6000)));
  // the coexistence point where both rates vanish: handling time 0.5 gives prey x* = m / (a (e - m h)) = 0.2 / (0.5 - 0.1)
  out.writeln("coexistence point: prey x* = ", 0.2 / (1.0 * (0.5 - 0.2 * 0.5)), ", predators y* = ", 1.0 * (1.0 - 0.5 / 1.5) * (1.0 + 1.0 * 0.5 * 0.5) / 1.0);
}
