#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto g = sp::box({20, 30}, {2.0, 3.0}, sp::Boundary::Periodic);
  out.writeln("dimensions =", g.dim());
  out.writeln("cell widths =", g.axes[0].spacing(), g.axes[1].spacing());
  out.writeln("periodic:", g.axes[0].lower == sp::Boundary::Periodic, g.axes[1].upper == sp::Boundary::Periodic);
}
