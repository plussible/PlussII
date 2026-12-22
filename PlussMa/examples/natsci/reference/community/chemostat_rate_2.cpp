#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mu_max = pluss::make_series({1.0}), half = pluss::make_series({2.0}), mortality = pluss::make_series({0.2}), yield = pluss::make_series({0.5});
  const auto state = pluss::make_series({0.0, 0.1, 5.0, 0.1, 5.0, 0.0}).reshape({3, 2});
  out.writeln("rates (R = 0, N = 0.1)  =", com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).select(0, 0).items<double>());
  out.writeln("rates (R = 5, N = 0.1)  =", com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).select(0, 1).items<double>());
  out.writeln("rates (R = 5, N = 0.0)  =", com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).select(0, 2).items<double>());
}
