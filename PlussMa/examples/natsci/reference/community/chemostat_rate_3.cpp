#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mu_max = pluss::make_series({1.0, 0.8}), half = pluss::make_series({2.0, 1.0}), mortality = pluss::make_series({0.2, 0.2}), yield = pluss::make_series({0.5, 0.5});
  out.writeln("R* =", com::r_star(mu_max, half, mortality).items<double>());
  auto state = pluss::make_series({5.0, 0.5, 0.5});
  for (int step = 0; step <= 60000; ++step) {
    if (step % 15000 == 0)
      out.writeln("t =", step * 0.01, " state =", state.items<double>());
    state = state.add(com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).mul(0.01));
  }
}
