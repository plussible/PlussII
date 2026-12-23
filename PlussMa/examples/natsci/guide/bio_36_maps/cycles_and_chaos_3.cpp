#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace maps = biology::population::maps;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // the fixed point and the 2-cycle of the Ricker map at r = 2.3, with their multipliers; |multiplier| < 1 means the cycle is stable
  const double r = 2.3;
  const auto f = [&](const pluss::Series &x) { return maps::ricker(x, r); };
  const auto df = [&](const pluss::Series &x) { return maps::ricker_derivative(x, r); };
  const auto fixed = maps::periodic_point(f, df, vec({0.9}), 1);
  out.writeln("fixed point ", flat(fixed.point), ", multiplier ", flat(fixed.multiplier), ", converged ", fixed.converged ? "yes" : "no");
  const auto cycle = maps::periodic_point(f, df, vec({0.4}), 2);
  out.writeln("2-cycle point ", flat(cycle.point), ", multiplier ", flat(cycle.multiplier), ", converged ", cycle.converged ? "yes" : "no");
  // superstable cycles of the logistic map x -> r x (1 - x): the growth rate at which the critical point x = 1/2 returns to itself after 1, 2 and 4 steps
  const auto map = [](const pluss::Series &x, const pluss::Series &rr) { return maps::logistic(x, rr); };
  const double guess[] = {1.9, 3.2, 3.49};
  int k = 0;
  for (int period : {1, 2, 4})
    out.writeln("superstable growth rate of period ", period, ": ", flat(maps::superstable_parameter(map, 0.5, period, vec({guess[k++]})))[0]);
}
