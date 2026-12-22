#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // steps_per_delay sets the step tau / steps; invalid settings throw pluss::Error.
  const auto rate = [](const pluss::Series &x, const pluss::Series &xd) { return xd.sub(x); };
  const auto history = [](double) { return pluss::make_series({1.0}); };
  const auto path = delay::integrate(rate, history, 0.5, 1.0, 10);
  out.writeln("step =", path.times[1], " nodes =", path.times.size());
  try {
    delay::integrate(rate, history, -0.5, 1.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    delay::integrate(rate, history, 0.5, 1.0, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
