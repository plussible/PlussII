#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace community = population::community;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // three microbes sharing one nutrient: maximum growth rate, half-saturation constant and loss rate (per day)
  const auto mu_max = vec({1.0, 1.4, 0.9});
  const auto half = vec({2.0, 4.0, 0.8});
  const auto loss = vec({0.3, 0.3, 0.3});
  // R*: the nutrient level at which a species just breaks even; the species with the lowest R* wins
  const auto r_star = community::r_star(mu_max, half, loss);
  out.writeln("break-even nutrient R*       ", flat(r_star));
  // follow the nutrient and the three populations in a chemostat with dilution 0.3 and supply 10 (all yields 1)
  const auto yield = vec({1.0, 1.0, 1.0});
  const auto rate = [&](const pluss::Series &s) { return community::chemostat_rate(s, 0.3, 10.0, mu_max, half, loss, yield); };
  const auto start = vec({10.0, 0.5, 0.5, 0.5});
  for (double t : {10.0, 50.0, 200.0}) out.writeln("day ", t, "  (nutrient, populations) = ", flat(dynamics::simulate(rate, start, 0.0, t, 8000)));
}
