#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Hutchinson delayed logistic below the threshold settles at K = 10; two lanes start at 2 and 15 and are integrated together.
  const auto rate = [](const pluss::Series &x, const pluss::Series &xd) { return delay::hutchinson_rate(x, xd, 1.0, 10.0); };
  const auto history = [](double) { return pluss::make_series({2.0, 15.0}); };
  const auto path = delay::integrate(rate, history, 1.0, 40.0, 40);
  for (std::size_t t : {0, 5, 10, 20, 40})
    out.writeln("t =", path.times[t * 40], " N =", path.states[t * 40].items<double>());
}
