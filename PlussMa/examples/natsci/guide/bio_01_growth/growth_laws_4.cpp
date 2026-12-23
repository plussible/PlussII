#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace growth = biology::population::growth;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the integrator needs enough steps: with a fast growth rate r = 3, compare 1, 2, 8 and 200 steps with the closed form at time 2
  const auto n0 = vec({1.5});
  const auto rate = [](const pluss::Series &n) { return growth::logistic_rate(n, 3.0, 10.0); };
  out.writeln("closed form      = ", flat(growth::logistic(n0, 3.0, 10.0, 2.0)));
  for (int steps : {1, 2, 8, 200}) out.writeln(steps, " steps         = ", flat(dynamics::simulate(rate, n0, 0.0, 2.0, steps)));
  // and the rate r is per unit time: the same curve in days and in weeks differs by the factor 7
  out.writeln("r = 0.1 per day, 14 days  = ", flat(growth::logistic(n0, 0.1, 10.0, 14.0)));
  out.writeln("r = 0.1 per week, 2 weeks = ", flat(growth::logistic(n0, 0.1, 10.0, 2.0)));
}
